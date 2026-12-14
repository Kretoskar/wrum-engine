#pragma once

#include <unordered_map>

#include "imgui/imgui_impl_opengl3_loader.h"
#include "WrumCore/Core/Types.h"
#include "WrumCore/Math/Mat4.h"
#include "WrumCore/Math/Quat.h"
#include "WrumCore/ResourceHandling/ResourceID.h"

namespace Wrum
{
    struct Entity
    {
        Entity(u64 id) : Id(id) {}
        u64 Id;
    };
    
    constexpr u64 InvalidEntity = static_cast<u64>(-1);
    constexpr u32 MaxEntities = 2148;
    constexpr u32 InvalidEntityIndex = MaxEntities;
    
    struct Entities
    {
        [[nodiscard]] u32 GetCount() const;
        [[nodiscard]] u32 GetIndex(Entity entity) const;
        [[nodiscard]] Entity GetEntity(u32 index) const;

        Entity NewEntity();
        void DestroyEntity(Entity entity);
        
        Vec3 Positions[MaxEntities]{};
        Quat Rotations[MaxEntities]{};
        Vec3 Scales[MaxEntities]{};
        Mat4 Mat4s[MaxEntities]{};
        ResourceID MeshesIDs[MaxEntities]{};
        ResourceID MaterialsIDs[MaxEntities]{};
    
    private:
        u64 _nextId = 0;
        u64 _idByIndex[MaxEntities]{};
        std::unordered_map<u64, u32> _indexById;
    };
}
