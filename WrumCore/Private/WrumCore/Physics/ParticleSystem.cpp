#include "PCH.h"
#include "ParticleSolvers.h"

namespace Wrum
{
    ParticleSystem CreateParticleSystem(ArenaAllocator& arena, u32 particles, u32 distances, float stepSeconds)
    {
        ASSERT_MSG(stepSeconds > 0.0f && particles <= MaxEntities, "Invalid particle system settings")
        return {
            ArenaAllocator::NewArray<Particle>(arena, particles),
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
        const float weight = s.Positions[a].InvMass + s.Positions[b].InvMass;
        if (s.Positions[a].InvMass < 0.0f || s.Positions[b].InvMass < 0.0f || weight <= 0.0f)
            return false;

        const u32 i = s.DistanceCount++;
        s.Distances[i] = {a, b, restLength, alpha, 1.0f / (weight + alpha), 0.0f};

        // Link into both incident lists without changing the order used by XPBD and rendering.
        s.AVBDConstraints[i] = {s.AVBDVertices[a].First, s.AVBDVertices[b].First, 1.0f / weight};
        s.AVBDVertices[a].First = s.AVBDVertices[b].First = i;
        return true;
    }

    bool StepParticles(ParticleSystem& s, Entities& entities, ParticleSolver solver,
                       Vec3 acceleration, float velocityRetention, u32 iterations)
    {
        // Resolve all handles before changing any simulation state.
        for (u32 i = 0; i < s.ParticleCount; ++i)
        {
            Particle& particle = s.Particles[i];
            if (particle.Index == InvalidEntityIndex || entities.GetEntity(particle.Index).Id != particle.Handle.Id)
                particle.Index = entities.GetIndex(particle.Handle);
            if (particle.Index == InvalidEntityIndex)
                return false;
        }

        const float h = s.StepSeconds;
        const float h2 = h * h;
        ParticlePosition* positions = s.Positions;
        for (u32 i = 0; i < s.ParticleCount; ++i)
        {
            const Particle& particle = s.Particles[i];
            const Vec3& p = entities.Positions[particle.Index];
            const Vec3& v = particle.Velocity;
            positions[i].P = positions[i].InvMass == 0.0f ? p : Vec3{
                p.x + (v.x * velocityRetention * h + acceleration.x * h2),
                p.y + (v.y * velocityRetention * h + acceleration.y * h2),
                p.z + (v.z * velocityRetention * h + acceleration.z * h2)};
        }

        if (solver == ParticleSolver::AVBD)
            SolveAVBD(s, iterations);
        else
            SolveXPBD(s, iterations);

        const float invH = 1.0f / h;
        for (u32 i = 0; i < s.ParticleCount; ++i)
        {
            Particle& particle = s.Particles[i];
            Vec3& old = entities.Positions[particle.Index];
            const Vec3& p = positions[i].P;
            particle.Velocity = {(p.x-old.x)*invH, (p.y-old.y)*invH, (p.z-old.z)*invH};
            old = p;
            entities.Mat4s[particle.Index].SetPosition(p);
        }
        return true;
    }
}
