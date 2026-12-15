#pragma once

#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "Framebuffer.h"
#include "Material.h"
#include "Mesh/Mesh.h"
#include "WrumCore/Rendering/Vertex.h"
#include "WrumCore/World/BigusEntitus.h"

namespace Wrum
{
    class Camera;
}

namespace Wrum
{
    class Renderer
    {
    public:
        Renderer(Camera* camera, const Entities& entities) : _camera(camera), _entities(entities)
        {
        }

        // TODO: remove
        void DrawMesh(Mesh& mesh, Material& material, const Mat4& transform);
        // Mesh submissions last one frame. Registered entities remain until destroyed.
        void AddMeshToRender(ResourceID mesh, ResourceID material, const Mat4& transform);
        void AddEntityToRender(const Entity& entity);
        void Render();

        std::vector<PointLight> PointLights;
        
    private:
        
        struct BatchKey
        {
            ResourceID MeshResource;
            ResourceID MaterialResource;
            bool operator==(const BatchKey& other) const = default;
        };
        struct BatchKeyHash
        {
            size_t operator()(const BatchKey& key) const
            {
                const size_t mesh = std::hash<ResourceID>{}(key.MeshResource);
                const size_t material = std::hash<ResourceID>{}(key.MaterialResource);
                return mesh ^ (material + 0x9e3779b9 + (mesh << 6) + (mesh >> 2));
            }
        };

        struct Batch
        {
            std::vector<Entity> Members;
            std::vector<Mat4> Transforms;
        };

        BatchKey GetBatchKey(u32 index) const;
        void CollectInstanceTransforms();
        void DrawBatch(const BatchKey& key, const std::vector<Mat4>& transforms);

        Camera* _camera;
        const Entities& _entities;
        std::unordered_set<u64> _registeredIds;
        std::unordered_map<BatchKey, Batch, BatchKeyHash> _batches;
    };
}
