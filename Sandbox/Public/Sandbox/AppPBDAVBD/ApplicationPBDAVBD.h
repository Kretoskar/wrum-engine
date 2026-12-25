#pragma once

#include "Sandbox/Application/Application.h"

namespace Wrum
{
    struct ParticleSystem;
}

namespace Sandbox
{
    class ApplicationPBDAVBD : public Application
    {
    public:
        void BeginPlay_Internal() override;
        void Tick_Internal(double dt) override;
        void EndPlay_Internal() override;
        
        Wrum::ParticleSystem* particleSystem;
    };
}
