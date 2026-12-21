#include "PCH.h"
#include "ParticleSolvers.h"

namespace Wrum
{
    ParticleSystem CreateParticleSystem(ArenaAllocator& arena, u32 particles, u32 distances, float stepSeconds)
    {
        ASSERT_MSG(stepSeconds > 0.0f, "Invalid particle system step duration")
        return {
            ArenaAllocator::NewArray<PhysicsParticle>(arena, particles),
            ArenaAllocator::NewArray<ParticlePosition>(arena, particles),
            ArenaAllocator::NewArray<DistanceConstraint>(arena, distances),
            particles, 0, distances, stepSeconds,
            ArenaAllocator::NewArray<AVBDVertex>(arena, particles),
            ArenaAllocator::NewArray<AVBDConstraint>(arena, distances)
        };
    }

    bool AddDistance(ParticleSystem& s, u32 a, u32 b, float restLength, float compliance)
    {
        if (a >= s.ParticleCount || b >= s.ParticleCount || a == b ||
            s.DistanceCount == s.DistanceCapacity || restLength < 0 || compliance < 0)
            return false;

        const float alpha = compliance / (s.StepSeconds * s.StepSeconds);
        const float weight = s.Particles[a].InvMass + s.Particles[b].InvMass;
        if (s.Particles[a].InvMass < 0.0f || s.Particles[b].InvMass < 0.0f || weight <= 0.0f)
            return false;

        const u32 i = s.DistanceCount++;
        s.Distances[i] = {a, b, restLength, alpha, 1.0f / (weight + alpha), 0.0f};

        // Link into both incident lists without changing the order used by XPBD.
        s.AVBDConstraints[i] = {s.AVBDVertices[a].First, s.AVBDVertices[b].First, 1.0f / weight};
        s.AVBDVertices[a].First = s.AVBDVertices[b].First = i;
        return true;
    }

    void StepParticles(ParticleSystem& s, ParticleSolver solver,
                       Vec3 acceleration, float velocityRetention, u32 iterations)
    {
        const float h = s.StepSeconds;
        const Vec3 accelerationStep = acceleration * (h * h);
        for (u32 i = 0; i < s.ParticleCount; ++i)
        {
            const PhysicsParticle& particle = s.Particles[i];
            ParticlePosition& predicted = s.PredictedPositions[i];
            predicted = {particle.Position, particle.InvMass};
            if (particle.InvMass > 0.0f)
                predicted.P += particle.Velocity * (velocityRetention * h) + accelerationStep;
        }

        if (solver == ParticleSolver::AVBD)
            SolveAVBD(s, iterations);
        else
            SolveXPBD(s, iterations);

        const float invH = 1.0f / h;
        for (u32 i = 0; i < s.ParticleCount; ++i)
        {
            PhysicsParticle& particle = s.Particles[i];
            const Vec3& position = s.PredictedPositions[i].P;
            particle.Velocity = (position - particle.Position) * invH;
            particle.Position = position;
        }
    }
}
