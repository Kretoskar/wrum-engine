#pragma once
#include "WrumCore/World/World.h"

namespace Wrum
{
    class Assets;
    class Renderer;
    class Framebuffer;
    class ResourceManager;
    class DebugRenderer;
    class Camera;
    class FlyCameraController;
    struct CameraSettings;
}

namespace Sandbox
{
    class SandboxUI;
    class SandboxWindow;

    class Application
    {
    public:
        Application() : 
            globalAppArena(sizeof(Wrum::World) + BIT_MEGA_BYTE(1), "Global"),
            renderingArena(BIT_MEGA_BYTE(1), "Rendering"),        
            physicsArena(BIT_MEGA_BYTE(1), "Physics")        
        {}
        

        bool Init();
        void Run();
        virtual void BeginPlay_Internal() {}
        virtual void Tick_Internal(f64 dt) {}
        virtual void EndPlay_Internal() {}

        Wrum::ArenaAllocator globalAppArena;
        Wrum::ArenaAllocator renderingArena;
        Wrum::ArenaAllocator physicsArena;

        Wrum::World* world;
        SandboxWindow* window;
        Wrum::CameraSettings* camSettings;
        Wrum::FlyCameraController* flyCam;
        Wrum::Camera* cam;
        Wrum::DebugRenderer* debugRenderer;
        Wrum::ResourceManager* resourceManager;
        Wrum::Framebuffer* framebuffer;
        SandboxUI* ui;
        Wrum::Renderer* renderer;
        Wrum::Assets* assets;
        
    };
}
