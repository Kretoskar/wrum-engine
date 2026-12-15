#pragma once

#include "WrumCore/World/BigusEntitus.h"

namespace Wrum
{
    class ArenaAllocator;
    struct AVBDVertex;
    struct AVBDConstraint;

    enum class ParticleSolver
    {
        XPBD,
        AVBD
    };

    struct Particle
    {
        Entity Handle{InvalidEntity};
        u32 Index = InvalidEntityIndex;
        Vec3 Velocity;
    };

    struct ParticlePosition
    {
        Vec3 P;
        float InvMass;
    };

    struct DistanceConstraint
    {
        u32 A, B;
        float RestLength;
        float Alpha; // Compliance / h^2, zero for a hard constraint.
        float InvDenominator, Lambda; // XPBD projection cache.
    };

    // Particle slots stay stable even when Entities compacts its storage.
    // Configure masses and step duration before adding constraints.
    struct ParticleSystem
    {
        Particle* Particles;
        ParticlePosition* Positions;
        DistanceConstraint* Distances;
        u32 ParticleCount, DistanceCount, DistanceCapacity;
        float StepSeconds;

        AVBDVertex* AVBDVertices;
        AVBDConstraint* AVBDConstraints;
    };

    ParticleSystem CreateParticleSystem(ArenaAllocator& arena, u32 particles, u32 distances, float stepSeconds);
    bool AddDistance(ParticleSystem& system, u32 a, u32 b, float restLength, float compliance);

    // The solver can change between steps. Both use entity positions and particle velocities.
    // Returns false without advancing if a particle entity was destroyed.
    bool StepParticles(ParticleSystem& system, Entities& entities, ParticleSolver solver,
                       Vec3 acceleration, float velocityRetention, u32 iterations);
}
