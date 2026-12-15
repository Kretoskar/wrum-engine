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
#include "WrumCore/Physics/ParticleSystem.h"
#include "WrumCore/Rendering/Material.h"
#include "WrumCore/Rendering/Renderer.h"
#include "WrumCore/ResourceHandling/ResourceManager.h"
#include "WrumCore/World/World.h"

using namespace Wrum;

// PCG hash gives each noise sample a repeatable value in [-1, 1).
static float WindSample(u32 index)
{
    const u32 state = index * 747796405u + 2891336453u;
    const u32 bits = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return static_cast<float>(((bits >> 22u) ^ bits) >> 8u) * (1.0f / 8388608.0f) - 1.0f;
}

static float WindNoise(double phase)
{
    const u32 index = static_cast<u32>(phase);
    const float t = static_cast<float>(phase - index);
    const float a = WindSample(index);
    return a + (WindSample(index + 1) - a) * (t * t * (3.0f - 2.0f * t));
}

static void ApplyClothWind(ParticleSystem& cloth, u32 columns, double seconds)
{
    // Slow gusts affect the whole sheet. Faster ripples travel left to right.
    const float gust = 3.0f + 5.0f * WindNoise(seconds * 0.9);
    for (u32 x = 0; x < columns; ++x)
    {
        const double phase = seconds * 2.5 + (columns - 1 - x) * 0.08;
        const float dv = (gust + 4.0f * WindNoise(phase + 31.0)) * cloth.StepSeconds;
        for (u32 i = x; i < cloth.ParticleCount; i += columns)
        {
            if (cloth.Positions[i].InvMass == 0.0f)
                continue;

            cloth.Particles[i].Velocity.x += 0.25f * dv;
            cloth.Particles[i].Velocity.z -= dv;
        }
    }
}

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
    Camera* cam =  ArenaAllocator::New<Camera>(globalAppArena, Vec3(0.0f, 2.4f, 5.0f), Vec3(0.0f, -0.1f, -1.0f), *camSettings, flyCam);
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

    constexpr u32 columns = 25;
    constexpr u32 rows = 17;
    constexpr u32 count = columns * rows;
    constexpr u32 edges = count * 2 - columns - rows;
    constexpr u32 diagonals = 2 * (columns - 1) * (rows - 1);
    constexpr float spacing = 0.15f;
    static_assert(count + 3 <= MaxEntities);

    // Tilt the sheet toward the camera so gravity starts a swing.
    const auto initialPosition = [](u32 x, u32 y)
    {
        return Vec3{(x - 0.5f * (columns - 1)) * spacing, 3.4f - 0.6f * y * spacing, 0.8f * y * spacing};
    };

    ParticleSystem cloth = CreateParticleSystem(globalAppArena, count, edges + diagonals, 1.0f / 240.0f);
    for (u32 i = 0; i < count; ++i)
    {
        const u32 x = i % columns;
        const u32 y = i / columns;
        const bool pinned = y == 0 && (x == 0 || x == columns - 1);
        const Vec3 position = initialPosition(x, y);
        const Entity entity = world->AddEntity(sphereResource, pinned ? simpleMaterialResource : pbrMaterialResource, position);
        const u32 index = entities.GetIndex(entity);
        entities.Scales[index] = pinned ? Vec3{0.06f, 0.06f, 0.06f} : Vec3{0.025f, 0.025f, 0.025f};
        entities.Mat4s[index].SetScale(entities.Scales[index]);
        renderer->AddEntityToRender(entity);
        cloth.Particles[i].Handle = entity;
        cloth.Particles[i].Index = index;
        cloth.Positions[i] = {position, pinned ? 0.0f : 1.0f};

        if (x > 0)
            AddDistance(cloth, i - 1, i, spacing, 1e-7f);
        if (y > 0)
            AddDistance(cloth, i - columns, i, spacing, 1e-7f);
    }

    // Keep shear constraints after the visible edges.
    for (u32 y = 1; y < rows; ++y)
    {
        for (u32 x = 1; x < columns; ++x)
        {
            const u32 i = y * columns + x;
            constexpr float diagonal = spacing * 1.41421356f;
            AddDistance(cloth, i - columns - 1, i, diagonal, 1e-5f);
            AddDistance(cloth, i - columns, i - 1, diagonal, 1e-5f);
        }
    }
    ASSERT_MSG(cloth.DistanceCount == edges + diagonals, "Incomplete cloth")
    double accumulator = 0.0;
    double windTime = 0.0;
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

        if (ui->ResetCloth)
        {
            for (u32 i = 0; i < count; ++i)
            {
                Particle& particle = cloth.Particles[i];
                const u32 index = entities.GetIndex(particle.Handle);
                if (index == InvalidEntityIndex)
                    continue;

                const Vec3 p = initialPosition(i % columns, i / columns);
                particle.Velocity = {};
                cloth.Positions[i].P = p;
                entities.Positions[index] = p;
                entities.Mat4s[index].SetPosition(p);
            }
            windTime = 0.0;
            accumulator = 0.0;
        }

        // Frame diagnostics report milliseconds. Bound catch-up after a stall.
        accumulator += (std::min)(dt * 0.001, 0.05);
        while (accumulator >= cloth.StepSeconds)
        {
            ApplyClothWind(cloth, columns, windTime);
            if (!StepParticles(cloth, entities, ui->Solver, {0.0f, -9.81f, 0.0f}, 0.997f, 6))
                break;
            windTime += cloth.StepSeconds;
            accumulator -= cloth.StepSeconds;
        }

        debugRenderer->BeginTransientLines();
        for (u32 i = 0; i < edges; ++i)
        {
            const DistanceConstraint& edge = cloth.Distances[i];
            debugRenderer->DrawLine(cloth.Positions[edge.A].P, cloth.Positions[edge.B].P, {0.2f, 0.8f, 1.0f});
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
