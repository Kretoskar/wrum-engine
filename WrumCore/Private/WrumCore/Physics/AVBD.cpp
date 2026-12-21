#include "PCH.h"
#include "ParticleSolvers.h"

#include <cmath>

namespace Wrum
{
    namespace
    {
        // AVBD (Giles, Diaz and Yuksel, 2025). Express the penalty in multiples of
        // reduced mass so the same settings work for free pairs and pinned endpoints.
        constexpr float InitialPenalty = 4.0f;
        constexpr float PenaltyGrowth = 10.0f;
        constexpr float MaxPenalty = 32.0f;

        // Symmetric 3x3 block for one particle. Inertia makes the block positive definite.
        struct VertexHessian
        {
            float xx, yy, zz;
            float xy = 0.0f, xz = 0.0f, yz = 0.0f;

            void AddDistance(const Vec3& n, float stiffness, float tangent)
            {
                // k nn^T + tangent (I - nn^T)
                const float k = stiffness - tangent;
                xx += tangent + k * n.x * n.x;
                yy += tangent + k * n.y * n.y;
                zz += tangent + k * n.z * n.z;
                xy += k * n.x * n.y;
                xz += k * n.x * n.z;
                yz += k * n.y * n.z;
            }

            Vec3 Solve(Vec3 rhs) const
            {
                // LDL^T factorization followed by forward and backward substitution.
                const float l10 = xy / xx;
                const float l20 = xz / xx;
                const float d1 = yy - l10 * xy;
                const float l21 = (yz - l20 * xy) / d1;
                const float d2 = zz - l20 * xz - l21 * l21 * d1;

                rhs.y -= l10 * rhs.x;
                rhs.z -= l20 * rhs.x + l21 * rhs.y;
                rhs.z /= d2;
                rhs.y = rhs.y / d1 - l21 * rhs.z;
                rhs.x = rhs.x / xx - l10 * rhs.y - l20 * rhs.z;
                return rhs;
            }
        };

        // Scale the whole objective by h^2. The inertial block is then mass * I,
        // and the compliant dual update is (lambda + penalty * C) / (1 + penalty * alpha).
        // At convergence C = alpha * lambda, including C = 0 for hard constraints.
        void SolveVertex(ParticleSystem& s, u32 i)
        {
            ParticlePosition& vertex = s.PredictedPositions[i];
            if (vertex.InvMass == 0.0f)
                return;

            const AVBDVertex& data = s.AVBDVertices[i];
            Vec3& p = vertex.P;
            const float mass = 1.0f / vertex.InvMass;
            VertexHessian hessian{mass, mass, mass};
            Vec3 rhs = (data.InertialPosition - p) * mass;

            for (u32 j = data.First; j != U32_MAX;)
            {
                const DistanceConstraint& c = s.Distances[j];
                const AVBDConstraint& state = s.AVBDConstraints[j];
                const bool isA = i == c.A;
                j = isA ? state.NextA : state.NextB;

                const Vec3 delta = s.PredictedPositions[c.A].P - s.PredictedPositions[c.B].P;
                const float sign = isA ? 1.0f : -1.0f;
                const float scale = 1.0f / (1.0f + state.Penalty * c.Alpha);
                const float stiffness = state.Penalty * scale;
                if (c.RestLength == 0.0f)
                {
                    // The length gradient is undefined at the target. Solve A - B = 0 directly.
                    rhs -= (state.Lambda + delta * state.Penalty) * (sign * scale);
                    hessian.xx += stiffness;
                    hessian.yy += stiffness;
                    hessian.zz += stiffness;
                    continue;
                }

                const float length = std::sqrt(delta.LenSq());
                const Vec3 n = length > 1e-8f ? delta * (1.0f / length) : Vec3{1.0f, 0.0f, 0.0f};
                const float force = (state.Lambda.x + state.Penalty * (length - c.RestLength)) * scale;
                rhs -= n * (sign * force);
                // Discard negative curvature under compression.
                const float tangent = length > 1e-8f && force > 0.0f ? force / length : 0.0f;
                hessian.AddDistance(n, stiffness, tangent);
            }
            p += hessian.Solve(rhs);
        }

        void UpdateDual(ParticleSystem& s, u32 j)
        {
            const DistanceConstraint& c = s.Distances[j];
            AVBDConstraint& state = s.AVBDConstraints[j];
            const Vec3 delta = s.PredictedPositions[c.A].P - s.PredictedPositions[c.B].P;
            const Vec3 error = c.RestLength == 0.0f ? delta : Vec3{std::sqrt(delta.LenSq()) - c.RestLength, 0.0f, 0.0f};
            const float scale = 1.0f / (1.0f + state.Penalty * c.Alpha);
            state.Lambda = (state.Lambda + error * state.Penalty) * scale;

            // Increase the penalty for unresolved error, excluding physical spring extension.
            const Vec3 residual = error - state.Lambda * c.Alpha;
            const float increase = PenaltyGrowth * state.ReducedMass * std::sqrt(residual.LenSq());
            state.Penalty = (std::min)(state.Penalty + increase, MaxPenalty * state.ReducedMass);
        }
    }

    void SolveAVBD(ParticleSystem& s, u32 iterations)
    {
        for (u32 i = 0; i < s.ParticleCount; ++i)
            s.AVBDVertices[i].InertialPosition = s.PredictedPositions[i].P;

        // Cold start each step so switching solvers never replays old constraint forces.
        for (u32 j = 0; j < s.DistanceCount; ++j)
        {
            AVBDConstraint& state = s.AVBDConstraints[j];
            state.Lambda = {};
            state.Penalty = InitialPenalty * state.ReducedMass;
        }

        for (u32 k = 0; k < iterations; ++k)
        {
            // Gauss-Seidel on positions, then update multipliers using the complete sweep.
            for (u32 i = 0; i < s.ParticleCount; ++i)
                SolveVertex(s, i);
            for (u32 j = 0; j < s.DistanceCount; ++j)
                UpdateDual(s, j);
        }
    }
}
