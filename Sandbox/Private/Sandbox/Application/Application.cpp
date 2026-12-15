#include "PCH.h"

#include "WrumCore/Core/EventSystem.h"
#include "WrumCore/Memory/ArenaAllocator.h"

#include "Sandbox/Application/Application.h"

#include "Sandbox/Window/SandboxUI.h"
#include "Sandbox/Window/SandboxWindow.h"
#include "WrumCore/Controllers/CameraController.h"
#include "WrumCore/Controllers/InputController.h"
#include "WrumCore/Core/Color.h"
#include "WrumCore/Core/FrameDiagnostics.h"
#include "WrumCore/Rendering/DebugRenderer.h"
#include "WrumCore/Core/Time.h"
#include "WrumCore/Math/MathCore.h"
#include "WrumCore/Math/Quat.h"
#include "WrumCore/Rendering/Material.h"
#include "WrumCore/Rendering/Renderer.h"
#include "WrumCore/ResourceHandling/ResourceManager.h"
#include "WrumCore/World/World.h"

using namespace Wrum;

void Sandbox::Application::Run()
{
    ArenaAllocator globalAppArena(sizeof(World) + BIT_MEGA_BYTE(1), "Global");
    ArenaAllocator renderingArena(BIT_MEGA_BYTE(1), "Rendering");
    
    Dispatcher::Init(globalAppArena);
    
    World* world = ArenaAllocator::New<World>(globalAppArena);
    Entities& entities = world->Entities;
    
    SandboxWindow* window = ArenaAllocator::New<SandboxWindow>(globalAppArena);
    window->Init();
    
    CameraSettings* camSettings = ArenaAllocator::New<CameraSettings>(globalAppArena);
    camSettings->_window = window;
    
    FlyCameraController* flyCam = ArenaAllocator::New<FlyCameraController>(globalAppArena);
    Camera* cam =  ArenaAllocator::New<Camera>(globalAppArena, Vec3(1.0f, 1.0f, 1.0f), Vec3(-0.5f, -0.5f, -0.5f), *camSettings, flyCam);
    flyCam->Init(cam);
    
    DebugRenderer* debugRenderer = ArenaAllocator::New<DebugRenderer>(renderingArena);
    debugRenderer->Init(renderingArena);
    
    ResourceManager* resourceManager = ArenaAllocator::New<ResourceManager>(globalAppArena);
    ResourceManager::SetInstance(resourceManager);
    
    Framebuffer* framebuffer = ArenaAllocator::New<Framebuffer>(renderingArena);
    framebuffer->Init(window->GetWidth(), window->GetHeight());
    window->SetFramebuffer(framebuffer);

    SandboxUI* ui = ArenaAllocator::New<SandboxUI>(globalAppArena);
    ui->Init(window->GetGlfwWindow());
    
    Renderer* renderer = ArenaAllocator::New<Renderer>(renderingArena, cam, entities);
    
    renderer->PointLights = 
    {
        {{1.5f, 2.0f, 1.5f}, {1.0f, 0.8f, 0.6f}, 15.0f},
        {{-1.0f, 1.0f, 0.0f}, {0.4f, 0.6f, 1.0f}, 8.0f}
    };
    
    ResourceID pbrShaderResource = resourceManager->MakeShaderResource("shaders/pbr.vert", "shaders/pbr.frag");
    resourceManager->LoadShader(pbrShaderResource);

    ResourceID simpleShaderResource = resourceManager->MakeShaderResource("shaders/pbr.vert", "shaders/vertexColor.frag");
    resourceManager->LoadShader(simpleShaderResource);

    ResourceID sphereResource = resourceManager->MakePrimitiveMeshResource(PrimitiveType::Sphere, Color::RED);
    resourceManager->LoadPrimitiveMesh(sphereResource);
    
    // TODO: collect texture memory data
    ResourceID diffuseMapResource = resourceManager->MakeTextureResource("../res/textures/scuffed-plastic3-alb.png");
    ResourceID roughnessMapResource = resourceManager->MakeTextureResource("../res/textures/scuffed-plastic-rough.png");
    ResourceID metallicMapResource = resourceManager->MakeTextureResource("../res/textures/scuffed-plastic-metal.png");
    ResourceID normalMapResource = resourceManager->MakeTextureResource("../res/textures/scuffed-plastic-normal.png");
    resourceManager->LoadTexture(diffuseMapResource);
    resourceManager->LoadTexture(roughnessMapResource);
    resourceManager->LoadTexture(metallicMapResource);
    resourceManager->LoadTexture(normalMapResource);
    
    ResourceID pbrMaterialResource = resourceManager->MakeMaterialResource(pbrShaderResource);
    // TODO: encode shader resource as path and add laod material maybe?
    Material* pbrMaterial = resourceManager->GetMaterial(pbrMaterialResource);
    pbrMaterial->diffuseMapResource = diffuseMapResource;
    pbrMaterial->roughnessMapResource = roughnessMapResource;
    pbrMaterial->metallicMapResource = metallicMapResource;
    pbrMaterial->normalMapResource = normalMapResource;

    ResourceID simpleMaterialResource = resourceManager->MakeMaterialResource(simpleShaderResource);

    constexpr i32 spheresX = 100;
    constexpr i32 spheresY = 10;
    constexpr i32 spheresZ = 10;
    static_assert(spheresX * spheresY * spheresZ + 3 <= MaxEntities);
    for (i32 x = 0; x < spheresX; ++x)
    {
        for (i32 y = 0; y < spheresY; ++y)
        {
            for (i32 z = 0; z < spheresZ; ++z)
            {
                const Vec3 position(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z));
                renderer->AddEntityToRender(world->AddEntity(sphereResource, pbrMaterialResource, position));
            }
        }
    }

    const auto addAxisArrow = [&](const Vec3& color, const Quat& rotation)
    {
        const ResourceID mesh = resourceManager->MakePrimitiveMeshResource(PrimitiveType::Arrow, color);
        resourceManager->LoadPrimitiveMesh(mesh);
        renderer->AddEntityToRender(world->AddEntity(mesh, simpleMaterialResource, Vec3::Zero, rotation));
    };

    addAxisArrow(Color::PASTEL_RED, Quat::FromRPY(MathCore::DegToRad(90.0f), 0.0f, 0.0f));
    addAxisArrow(Color::PASTEL_GREEN, Quat{});
    addAxisArrow(Color::PASTEL_BLUE, Quat::FromRPY(0.0f, 0.0f, MathCore::DegToRad(-90.0f)));
    
    double dt = 0.0;
    
    while (!window->GetShouldClose())
    {
        Time::Update();
        FrameDiagnostics::GatherFrameStart();
        dt = FrameDiagnostics::last;

        InputController::PollInput(*window);
        
        cam->Update(window->GetWidth(), window->GetHeight());

        Dispatcher::CallEvents();
        
        framebuffer->Bind();
        
        debugRenderer->Update(dt);
        for (const PointLight& light : renderer->PointLights)
        {
            debugRenderer->DrawLightBulb(light.Position, light.Color);
        }
        debugRenderer->Render(*cam);
        
        renderer->Render();
        
        framebuffer->Draw();

        ui->CreateFrame(dt);
        ui->Render();

        framebuffer->Bind();
        window->Update();
        
        FrameDiagnostics::GatherFrameEnd();
    }

    ui->Cleanup();
    renderer->~Renderer();
    world->~World();
    window->Shutdown();
}
