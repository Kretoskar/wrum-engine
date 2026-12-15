#include "PCH.h"
#include "WrumCore/Rendering/Renderer.h"

#include "WrumCore/Rendering/Camera.h"
#include "WrumCore/ResourceHandling/ResourceManager.h"

void Wrum::Renderer::DrawMesh(Mesh& mesh, Material& material, const Mat4& transform)
{
    material.Bind();
    Shader* shader = ResourceManager::GetInstance()->GetShader(material.BoundShaderResourceID);
    
    shader->SetModelMatrix(transform);
    shader->SetCameraPosition(_camera->Position);
    shader->SetVPMatrix(_camera->GetVPMatrix());
    shader->SetPointLights(PointLights);
    
    mesh.Bind();
    glDrawElements(GL_TRIANGLES, mesh.Indices.size(), GL_UNSIGNED_INT, 0);
}

void Wrum::Renderer::AddMeshToRender(ResourceID mesh, ResourceID material, const Mat4& transform)
{
    _batches[{mesh, material}].Transforms.push_back(transform);
}

Wrum::Renderer::BatchKey Wrum::Renderer::GetBatchKey(u32 index) const
{
    return {_entities.MeshesIDs[index], _entities.MaterialsIDs[index]};
}

void Wrum::Renderer::AddEntityToRender(const Entity& entity)
{
    const u32 index = _entities.GetIndex(entity);
    if (index != InvalidEntityIndex && _registeredIds.insert(entity.Id).second)
    {
        _batches[GetBatchKey(index)].Members.push_back(entity);
    }
}

void Wrum::Renderer::CollectInstanceTransforms()
{
    std::vector<u32> movedIndices;
    for (auto& [key, batch] : _batches)
    {
        std::erase_if(batch.Members, [&](Entity entity)
        {
            const u32 index = _entities.GetIndex(entity);
            if (index == InvalidEntityIndex)
            {
                _registeredIds.erase(entity.Id);
                return true;
            }
            if (GetBatchKey(index) != key)
            {
                movedIndices.push_back(index);
                return true;
            }

            batch.Transforms.push_back(_entities.Mat4s[index]);
            return false;
        });
    }

    // Inserting a new mesh/material pair can invalidate the batch iterators.
    for (const u32 index : movedIndices)
    {
        Batch& batch = _batches[GetBatchKey(index)];
        batch.Members.push_back(_entities.GetEntity(index));
        batch.Transforms.push_back(_entities.Mat4s[index]);
    }
}

void Wrum::Renderer::DrawBatch(const BatchKey& key, const std::vector<Mat4>& transforms)
{
    if (!IsResourceIDValid(key.MeshResource) || !IsResourceIDValid(key.MaterialResource))
    {
        return;
    }

    ResourceManager* resources = ResourceManager::GetInstance();
    Mesh* mesh = resources->GetMesh(key.MeshResource);
    Material* material = resources->GetMaterial(key.MaterialResource);
    if (mesh == nullptr || material == nullptr)
    {
        return;
    }

    Shader* shader = resources->GetShader(material->BoundShaderResourceID);
    if (shader == nullptr)
    {
        return;
    }
    material->Bind();
    shader->SetCameraPosition(_camera->Position);
    shader->SetVPMatrix(_camera->GetVPMatrix());
    shader->SetPointLights(PointLights);

    mesh->BindInstanceTransforms(transforms);
    glDrawElementsInstanced(GL_TRIANGLES, static_cast<GLsizei>(mesh->Indices.size()), GL_UNSIGNED_INT, 0,
        static_cast<GLsizei>(transforms.size()));
}

void Wrum::Renderer::Render()
{
    CollectInstanceTransforms();
    for (auto& [key, batch] : _batches)
    {
        if (!batch.Transforms.empty())
        {
            DrawBatch(key, batch.Transforms);
            batch.Transforms.clear();
        }
    }
    std::erase_if(_batches, [](const auto& entry) { return entry.second.Members.empty(); });
}
