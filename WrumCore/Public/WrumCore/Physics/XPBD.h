#pragma once

#include "WrumCore/Physics/ParticleSystem.h"

namespace Wrum
{
    // Existing XPBD setups can also be stepped with StepParticles and ParticleSolver::AVBD.
    using XPBD = ParticleSystem;
    using XPBDParticle = PhysicsParticle;
    using XPBDPosition = ParticlePosition;
    using XPBDDistance = DistanceConstraint;

    inline XPBD CreateXPBD(ArenaAllocator& arena, u32 particles, u32 distances, float stepSeconds)
    {
        return CreateParticleSystem(arena, particles, distances, stepSeconds);
    }

    inline void StepXPBD(XPBD& system, Vec3 acceleration, float velocityRetention, u32 iterations)
    {
        StepParticles(system, ParticleSolver::XPBD, acceleration, velocityRetention, iterations);
    }
}
