#include "PCH.h"
#include "WrumCore/World/World.h"

namespace Wrum
{
    Entity World::AddEntity(ResourceID mesh, ResourceID material, const Vec3& position, Quat rotation)
    {
        const Entity entity = Entities.NewEntity();
        const u32 index = Entities.GetIndex(entity);
        if (index == InvalidEntityIndex)
        {
            LOG_ERROR("Failed to create scene entity")
            return InvalidEntity;
        }

        Entities.Positions[index] = position;
        Entities.Rotations[index] = rotation;
        Entities.Mat4s[index] = rotation.ToMat4();
        Entities.Mat4s[index].SetPosition(position);
        Entities.MeshesIDs[index] = mesh;
        Entities.MaterialsIDs[index] = material;
        
        return entity;
    }
}