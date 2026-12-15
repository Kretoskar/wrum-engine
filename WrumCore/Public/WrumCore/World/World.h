#pragma once
#include "BigusEntitus.h"

namespace Wrum
{
    struct World
    {
        Entity AddEntity(ResourceID mesh, ResourceID material, const Vec3& position, Quat rotation = {});
        
        Entities Entities;
    };
}
