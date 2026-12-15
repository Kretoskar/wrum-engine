#pragma once

#include "WrumCore/World/BigusEntitus.h"

namespace Wrum
{
    class ArenaAllocator;

    struct XPBDParticle
    {
        Entity Handle{InvalidEntity};
        u32 Index = InvalidEntityIndex;
        Vec3 Velocity;
    };

    struct XPBDPosition
    {
        Vec3 P;
        float InvMass;
    };

    struct XPBDDistance
    {
        u32 A, B;
        float RestLength, Alpha, InvDenominator, Lambda;
    };

    // Particle slots stay stable even when Entities compacts its storage.
    // Configure masses and step duration before adding constraints.
    struct XPBD
    {
        XPBDParticle* Particles;
        XPBDPosition* Positions;
        XPBDDistance* Distances;
        u32 ParticleCount, DistanceCount, DistanceCapacity;
        float StepSeconds;
    };

    XPBD CreateXPBD(ArenaAllocator& arena, u32 particles, u32 distances, float stepSeconds);
    bool AddDistance(XPBD& solver, u32 a, u32 b, float restLength, float compliance);
    // Returns false without advancing if a particle entity was destroyed.
    bool StepXPBD(XPBD& solver, Entities& entities, Vec3 acceleration, float velocityRetention, u32 iterations);
}
