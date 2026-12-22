#pragma once

#include "WrumCore/Physics/ParticleSystem.h"
#include "WrumCore/ResourceHandling/ResourceID.h"

namespace Wrum
{
    class Renderer;
    class ResourceManager;
    class Shader;
}

namespace Sandbox
{
    struct Ragdoll
    {
        Ragdoll(Wrum::ArenaAllocator& arena, float stepSeconds);
        void Reset();
        void Toss();
        void Step(Wrum::ParticleSolver solver);

        Wrum::ParticleSystem Body;
    };

    class RagdollRenderer
    {
    public:
        RagdollRenderer(Wrum::ResourceManager& resources, Wrum::ResourceID shader);
        void Draw(Wrum::Renderer& renderer, const Ragdoll& ragdoll) const;

    private:
        Wrum::ResourceID _material, _shell, _joint, _accent;
        Wrum::ResourceID _floor, _floorMaterial;
        Wrum::Shader* _floorShader;
    };
}
