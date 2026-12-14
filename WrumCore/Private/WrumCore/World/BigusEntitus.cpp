#include "pch.h"
#include "WrumCore/World/BigusEntitus.h"

namespace Wrum
{
    u32 Entities::GetCount() const
    {
        return static_cast<u32>(_indexById.size());
    }

    u32 Entities::GetIndex(Entity entity) const
    {
        const auto it = _indexById.find(entity.Id);
        return it == _indexById.end() ? InvalidEntityIndex : it->second;
    }

    Entity Entities::GetEntity(uint32_t index) const
    {
        return Entity{index < GetCount() ? _idByIndex[index] : InvalidEntity};
    }

    Entity Entities::NewEntity()
    {
        const u32 index = GetCount();
        if (index == MaxEntities || _nextId == InvalidEntity)
        {
            return InvalidEntity;
        }

        const u64 id = _nextId++;
        _indexById.emplace(id, index);
        _idByIndex[index] = id;
            
        Positions[index] = Vec3{};
        Rotations[index] = Quat{};
        Scales[index] = Vec3{1.f, 1.f, 1.f};
        Mat4s[index] = Mat4{};
        MeshesIDs[index] = INVALID_RESOURCE_ID;
        MaterialsIDs[index] = INVALID_RESOURCE_ID;
            
        return Entity{id};
    }

    void Entities::DestroyEntity(Entity entity)
    {
        const auto it = _indexById.find(entity.Id);
        if (it == _indexById.end())
        {
            return;
        }

        const u32 index = it->second;
        const u32 last = GetCount() - 1;
        _indexById.erase(it);
            
        if (index != last)
        {
            const u64 movedId = _idByIndex[last];
            _idByIndex[index] = movedId;
            _indexById.at(movedId) = index;
            Positions[index] = Positions[last];
            Rotations[index] = Rotations[last];
            Scales[index] = Scales[last];
            Mat4s[index] = Mat4s[last];
            MeshesIDs[index] = MeshesIDs[last];
            MaterialsIDs[index] = MaterialsIDs[last];
        }
    }
}
