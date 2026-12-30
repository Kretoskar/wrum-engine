#pragma once
#include "WrumCore/Math/Vec3.h"

namespace Wrum
{
    struct ParticleSystem
    {
        ParticleSystem(ArenaAllocator& arena, u32 num)
            : num(num),
            positions(ArenaAllocator::NewArray<Vec3>(arena, num)),
            invMasses(ArenaAllocator::NewArrayBuiltIn<f32>(arena, num))
        {} 
        
        u32 num;
        Vec3* positions;
        f32* invMasses;
    };
}
