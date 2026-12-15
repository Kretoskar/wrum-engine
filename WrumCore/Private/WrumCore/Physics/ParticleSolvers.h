#pragma once

#include "WrumCore/Physics/ParticleSystem.h"

namespace Wrum
{
    struct AVBDVertex
    {
        Vec3 InertialPosition;
        u32 First = U32_MAX;
    };

    struct AVBDConstraint
    {
        u32 NextA, NextB;
        float ReducedMass;
        float Penalty = 0.0f;
        // A distance uses x only. A zero-length attachment constrains all three axes.
        Vec3 Lambda;
    };

    void SolveXPBD(ParticleSystem& system, u32 iterations);
    void SolveAVBD(ParticleSystem& system, u32 iterations);
}
