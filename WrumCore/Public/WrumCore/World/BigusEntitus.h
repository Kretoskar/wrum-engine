#pragma once

#include "imgui/imgui_impl_opengl3_loader.h"
#include "WrumCore/Containers/StaticVersionedArray.h"
#include "WrumCore/Math/Mat4.h"
#include "WrumCore/ResourceHandling/ResourceID.h"

namespace Wrum
{
    typedef u64 Entity;
    
    constexpr u64 InvalidEntity = static_cast<u64>(-1);
    constexpr u32 MaxEntities = 2148;
    
    struct Entities
    {
        Entity NewEntity()
        {
            auto handle = Positions.Add();
            Rotations.Add();
            Scales.Add();
            MeshesIDs.Add();
            MaterialsIDs.Add();
            
            return MakeEntity(handle.Index, handle.Version);
        }
        
        void DestroyEntity(Entity entity)
        {
            Positions.Remove(GetIndex(entity), GetVersion(entity));
            Rotations.Remove(GetIndex(entity), GetVersion(entity));
            Scales.Remove(GetIndex(entity), GetVersion(entity));
            MeshesIDs.Remove(GetIndex(entity), GetVersion(entity));
            MaterialsIDs.Remove(GetIndex(entity), GetVersion(entity));
        }
        
        StaticVersionedArray<Vec3, MaxEntities> Positions;
        StaticVersionedArray<Vec3, MaxEntities> Rotations;
        StaticVersionedArray<Vec3, MaxEntities> Scales;
        StaticVersionedArray<ResourceID, MaxEntities> MeshesIDs;
        StaticVersionedArray<ResourceID, MaxEntities> MaterialsIDs;
    
    private:
        [[nodiscard]] FORCE_INLINE Entity MakeEntity(u32 idx, u32 version)
        {
            return static_cast<u64>(idx) << 32 | version;
        }
        
        [[nodiscard]] FORCE_INLINE u32 GetIndex(Entity entity)
        {
            return static_cast<u32>(entity >> 32);
        }
        
        [[nodiscard]] FORCE_INLINE u32 GetVersion(Entity entity)
        {
            return static_cast<u32>(entity);
        }
    };
}