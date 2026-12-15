#include "PCH.h"
#include "WrumCore/Physics/XPBD.h"

#include <cmath>

namespace Wrum
{
    XPBD CreateXPBD(ArenaAllocator& arena, u32 particles, u32 distances, float stepSeconds)
    {
        ASSERT_MSG(stepSeconds > 0.0f && particles <= MaxEntities, "Invalid XPBD settings")
        return {
            ArenaAllocator::NewArray<XPBDParticle>(arena, particles),
            ArenaAllocator::NewArray<XPBDPosition>(arena, particles),
            ArenaAllocator::NewArray<XPBDDistance>(arena, distances),
            particles, 0, distances, stepSeconds
        };
    }

    bool AddDistance(XPBD& s, u32 a, u32 b, float restLength, float compliance)
    {
        if (a >= s.ParticleCount || b >= s.ParticleCount || a == b ||
            s.DistanceCount == s.DistanceCapacity || restLength < 0 || compliance < 0)
            return false;

        const float alpha = compliance / (s.StepSeconds * s.StepSeconds);
        const float weight = s.Positions[a].InvMass + s.Positions[b].InvMass;
        if (weight <= 0.0f)
            return false;

        s.Distances[s.DistanceCount++] = {a, b, restLength, alpha, 1.0f / (weight + alpha), 0.0f};
        return true;
    }

    bool StepXPBD(XPBD& s, Entities& entities, Vec3 acceleration, float velocityRetention, u32 iterations)
    {
        const float h = s.StepSeconds;
        const float h2 = h * h;
        XPBDPosition* positions = s.Positions;
        for (u32 i = 0; i < s.ParticleCount; ++i)
        {
            XPBDParticle& particle = s.Particles[i];
            if (particle.Index == InvalidEntityIndex || entities.GetEntity(particle.Index).Id != particle.Handle.Id)
                particle.Index = entities.GetIndex(particle.Handle);
            if (particle.Index == InvalidEntityIndex)
                return false;

            const Vec3& p = entities.Positions[particle.Index];
            const Vec3& v = particle.Velocity;
            positions[i].P = positions[i].InvMass == 0.0f ? p : Vec3{
                p.x + (v.x * velocityRetention * h + acceleration.x * h2),
                p.y + (v.y * velocityRetention * h + acceleration.y * h2),
                p.z + (v.z * velocityRetention * h + acceleration.z * h2)};
        }

        // Gauss-Seidel projection. Accumulate multipliers only within this step.
        for (u32 k = 0; k < iterations; ++k)
        {
            for (u32 i = 0; i < s.DistanceCount; ++i)
            {
                XPBDDistance& c = s.Distances[i];
                XPBDPosition& a = positions[c.A];
                XPBDPosition& b = positions[c.B];
                float x = a.P.x - b.P.x;
                float y = a.P.y - b.P.y;
                float z = a.P.z - b.P.z;
                float length = std::sqrt(x*x + y*y + z*z);
                if (k == 0)
                    c.Lambda = 0.0f;
                if (length < 1e-8f)
                {
                    // Coincident endpoints have no unique gradient.
                    x = 1.0f;
                    y = z = length = 0.0f;
                }
                const float dl = (c.RestLength - length - c.Alpha * c.Lambda) * c.InvDenominator;
                c.Lambda += dl;
                const float scale = length > 0.0f ? dl / length : dl;
                const float wa = a.InvMass * scale;
                const float wb = b.InvMass * scale;
                a.P.x += wa * x;
                a.P.y += wa * y;
                a.P.z += wa * z;
                b.P.x -= wb * x;
                b.P.y -= wb * y;
                b.P.z -= wb * z;
            }
        }

        const float invH = 1.0f / h;
        for (u32 i = 0; i < s.ParticleCount; ++i)
        {
            XPBDParticle& particle = s.Particles[i];
            Vec3& old = entities.Positions[particle.Index];
            const Vec3& p = positions[i].P;
            particle.Velocity = {(p.x-old.x)*invH, (p.y-old.y)*invH, (p.z-old.z)*invH};
            old = p;
            entities.Mat4s[particle.Index].SetPosition(p);
        }
        return true;
    }
}
