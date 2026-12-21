#pragma once

#include "WrumCore/Core/Types.h"
#include "WrumCore/Math/Vec3.h"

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

    struct PhysicsParticle
    {
        Vec3 Position;
        float InvMass = 1.0f;
        Vec3 Velocity;
    };

    // Compact working set for constraint iterations, rebuilt at the start of each step.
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

    // Configure masses and step duration before adding constraints.
    struct ParticleSystem
    {
        PhysicsParticle* Particles;
        ParticlePosition* PredictedPositions;
        DistanceConstraint* Distances;
        u32 ParticleCount, DistanceCount, DistanceCapacity;
        float StepSeconds;

        AVBDVertex* AVBDVertices;
        AVBDConstraint* AVBDConstraints;
    };

    ParticleSystem CreateParticleSystem(ArenaAllocator& arena, u32 particles, u32 distances, float stepSeconds);
    bool AddDistance(ParticleSystem& system, u32 a, u32 b, float restLength, float compliance);

    // Both solvers advance the same particle state and can be switched between steps.
    void StepParticles(ParticleSystem& system, ParticleSolver solver,
                       Vec3 acceleration, float velocityRetention, u32 iterations);
}
