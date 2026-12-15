#pragma once

#include "WrumCore/Physics/ParticleSystem.h"

namespace Wrum
{
    // Existing XPBD setups can also be stepped with StepParticles and ParticleSolver::AVBD.
    using XPBD = ParticleSystem;
    using XPBDParticle = Particle;
    using XPBDPosition = ParticlePosition;
    using XPBDDistance = DistanceConstraint;

    inline XPBD CreateXPBD(ArenaAllocator& arena, u32 particles, u32 distances, float stepSeconds)
    {
        return CreateParticleSystem(arena, particles, distances, stepSeconds);
    }

    inline bool StepXPBD(XPBD& system, Entities& entities, Vec3 acceleration, float velocityRetention, u32 iterations)
    {
        return StepParticles(system, entities, ParticleSolver::XPBD, acceleration, velocityRetention, iterations);
    }
}
