#pragma once
#include "WrumCore/Math/Vec3.h"

namespace Wrum
{
    struct ParticleSystem
    {
        std::vector<Vec3> positions;
        std::vector<f32> invMasses;
    };
    
    
}
