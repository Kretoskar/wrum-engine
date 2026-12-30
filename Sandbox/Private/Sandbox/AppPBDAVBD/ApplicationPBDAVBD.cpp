#include "PCH.h"

#include "Sandbox/AppPBDAVBD/ApplicationPBDAVBD.h"

#include "WrumCore/Core/Color.h"
#include "WrumCore/Physics/ParticleSystem.h"
#include "WrumCore/Rendering/DebugRenderer.h"
#include "WrumCore/Rendering/Renderer.h"

namespace Sandbox
{
    void ApplicationPBDAVBD::BeginPlay_Internal()
    {
        renderer->PointLights = 
        {
            {{1.5f, 2.0f, 1.5f}, {1.0f, 0.8f, 0.6f}, 15.0f},
            {{-1.0f, 1.0f, 0.0f}, {0.4f, 0.6f, 1.0f}, 8.0f}
        };
        
        particleSystem = Wrum::ArenaAllocator::New<Wrum::ParticleSystem>(physicsArena, physicsArena, 128);
        for (u32 i = 0; i < 128; ++i)
        {
            particleSystem->positions[i] = {i * 0.1f, i * 0.1f, i * 0.1f};
            particleSystem->invMasses[i] = 1.0f;
        }
    }

    void ApplicationPBDAVBD::Tick_Internal(double dt)
    {
        for (u32 i = 0; i < 128; ++i)
        {
            debugRenderer->DrawSphere(particleSystem->positions[i], 0.1f, Wrum::Color::RED);
        }
    }

    void ApplicationPBDAVBD::EndPlay_Internal()
    {
    }
}
