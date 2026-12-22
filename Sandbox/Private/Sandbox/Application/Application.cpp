#include "PCH.h"

#include <cmath>

#include "WrumCore/Core/EventSystem.h"
#include "WrumCore/Memory/ArenaAllocator.h"

#include "Sandbox/Application/Application.h"
#include "Ragdoll.h"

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
#include "WrumCore/Rendering/Mesh/Mesh.h"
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
            PhysicsParticle& particle = cloth.Particles[i];
            if (particle.InvMass == 0.0f)
                continue;

            particle.Velocity.x += 0.25f * dv;
            particle.Velocity.z -= dv;
        }
    }
}

static void WriteClothSurface(const ParticleSystem& cloth, Vertices& vertices, const std::vector<u32>& indices)
{
    for (u32 i = 0; i < cloth.ParticleCount; ++i)
    {
        vertices.Positions[i] = cloth.Particles[i].Position;
        vertices.Normals[i] = {};
    }

    // Accumulate area-weighted face normals at the shared grid vertices.
    const auto& positions = vertices.Positions;
    for (size_t t = 0; t < indices.size(); t += 3)
    {
        const u32 a = indices[t], b = indices[t + 1], c = indices[t + 2];
        const Vec3 normal = Vec3::Cross(positions[b] - positions[a], positions[c] - positions[a]);
        vertices.Normals[a] += normal;
        vertices.Normals[b] += normal;
        vertices.Normals[c] += normal;
    }
    for (Vec3& normal : vertices.Normals)
    {
        const float lengthSq = normal.LenSq();
        normal = lengthSq > 1e-12f ? normal * (1.0f / std::sqrt(lengthSq)) : Vec3{0.0f, 0.0f, 1.0f};
    }
}

static ResourceID CreateClothMesh(ResourceManager& resources, const ParticleSystem& cloth, u32 columns, u32 rows)
{
    ASSERT_MSG(columns > 1 && rows > 1 && columns * rows == cloth.ParticleCount, "Invalid cloth grid")
    Vertices vertices;
    vertices.Reserve(cloth.ParticleCount);
    std::vector<u32> indices;
    indices.reserve(6 * (columns - 1) * (rows - 1));

    // Tile the weave every eight cells in both directions. UVs stay fixed as the cloth stretches.
    constexpr float uvStep = 1.0f / 8.0f;
    for (u32 y = 0; y < rows; ++y)
    {
        for (u32 x = 0; x < columns; ++x)
        {
            vertices.Add({}, {}, Color::WHITE, {x * uvStep, y * uvStep});
            if (x + 1 < columns && y + 1 < rows)
            {
                const u32 top = y * columns + x;
                const u32 bottom = top + columns;
                indices.insert(indices.end(), {top, bottom, top + 1, top + 1, bottom, bottom + 1});
            }
        }
    }

    WriteClothSurface(cloth, vertices, indices);
    return resources.MakeDynamicMeshResource(std::move(vertices), std::move(indices));
}

void Sandbox::Application::Run()
{
    ArenaAllocator globalAppArena(sizeof(World) + BIT_MEGA_BYTE(1), "Global");
    ArenaAllocator renderingArena(BIT_MEGA_BYTE(1), "Rendering");
    
    Dispatcher::Init(globalAppArena);
    
    World* world = ArenaAllocator::New<World>(globalAppArena);
    
    SandboxWindow* window = ArenaAllocator::New<SandboxWindow>(globalAppArena);
    window->Init();
    
    CameraSettings* camSettings = ArenaAllocator::New<CameraSettings>(globalAppArena);
    camSettings->_window = window;
    camSettings->_FOVdeg = 48.0f;
    
    FlyCameraController* flyCam = ArenaAllocator::New<FlyCameraController>(globalAppArena);
    Camera* cam = ArenaAllocator::New<Camera>(globalAppArena, Vec3(0.0f, 3.8f, 4.3f), Vec3(0.0f, -0.5f, -1.0f), *camSettings, flyCam);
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
    
    Renderer* renderer = ArenaAllocator::New<Renderer>(renderingArena, cam, world->Entities);
    
    renderer->PointLights = 
    {
        {{2.2f, 4.6f, 3.8f}, {1.0f, 0.85f, 0.7f}, 65.0f},
        {{-2.6f, 2.7f, 2.3f}, {0.5f, 0.75f, 1.0f}, 30.0f},
        {{0.0f, 3.0f, -4.0f}, {0.85f, 0.9f, 1.0f}, 36.0f}
    };
    
    ResourceID pbrShaderResource = resourceManager->MakeShaderResource("shaders/pbr.vert", "shaders/pbr.frag");
    resourceManager->LoadShader(pbrShaderResource);

    ResourceID simpleShaderResource = resourceManager->MakeShaderResource("shaders/pbr.vert", "shaders/vertexColor.frag");
    resourceManager->LoadShader(simpleShaderResource);

    const ResourceID clothMaterialResource = resourceManager->MakeMaterialResource(pbrShaderResource);
    Material* clothMaterial = resourceManager->GetMaterial(clothMaterialResource);
    clothMaterial->diffuseMapResource = resourceManager->MakeTextureResource("../res/textures/cloth-albedo.png");
    clothMaterial->normalMapResource = resourceManager->MakeTextureResource("../res/textures/cloth-normal.png");
    clothMaterial->roughness = 0.85f;
    clothMaterial->twoSided = true;
    for (ResourceID map : {clothMaterial->diffuseMapResource, clothMaterial->normalMapResource})
    {
        if (Texture* texture = resourceManager->LoadTexture(map))
            texture->SetFiltering(GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR);
    }

    ResourceID simpleMaterialResource = resourceManager->MakeMaterialResource(simpleShaderResource);

    constexpr float stepSeconds = 1.0f / 240.0f;
    Ragdoll ragdoll(globalAppArena, stepSeconds);
    RagdollRenderer ragdollRenderer(*resourceManager, pbrShaderResource);
    bool ragdollRunning = false;

    constexpr u32 columns = 25;
    constexpr u32 rows = 17;
    constexpr u32 count = columns * rows;
    constexpr u32 edges = count * 2 - columns - rows;
    constexpr u32 diagonals = 2 * (columns - 1) * (rows - 1);
    constexpr float spacing = 0.15f;

    // Tilt the sheet toward the camera so gravity starts a swing.
    const auto initialPosition = [](u32 x, u32 y)
    {
        return Vec3{(x - 0.5f * (columns - 1)) * spacing, 3.4f - 0.6f * y * spacing, 0.8f * y * spacing};
    };

    ParticleSystem cloth = CreateParticleSystem(globalAppArena, count, edges + diagonals, stepSeconds);
    for (u32 i = 0; i < count; ++i)
    {
        const u32 x = i % columns;
        const u32 y = i / columns;
        const bool pinned = y == 0 && (x == 0 || x == columns - 1);
        cloth.Particles[i] = {initialPosition(x, y), pinned ? 0.0f : 1.0f};

        if (x > 0)
            AddDistance(cloth, i - 1, i, spacing, 1e-7f);
        if (y > 0)
            AddDistance(cloth, i - columns, i, spacing, 1e-7f);
    }

    // Add shear constraints after the structural constraints.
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

    const ResourceID clothMeshResource = CreateClothMesh(*resourceManager, cloth, columns, rows);
    Mesh* clothMesh = resourceManager->GetMesh(clothMeshResource);
    ASSERT_MSG(clothMesh, "Failed to create cloth mesh")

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
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        if (ui->Action != SandboxUI::RagdollAction::None)
        {
            if (ui->Action == SandboxUI::RagdollAction::Toss)
                ragdoll.Toss();
            else
                ragdoll.Reset();
            ragdollRunning = ui->Action != SandboxUI::RagdollAction::Reset;
            accumulator = 0.0;
        }

        bool clothChanged = ui->ResetCloth;
        if (ui->ResetCloth)
        {
            for (u32 i = 0; i < count; ++i)
            {
                PhysicsParticle& particle = cloth.Particles[i];
                particle.Position = initialPosition(i % columns, i / columns);
                particle.Velocity = {};
            }
            windTime = 0.0;
            accumulator = 0.0;
        }

        // Frame diagnostics report milliseconds. Bound catch-up after a stall.
        accumulator += (std::min)(dt * 0.001, 0.05);
        while (accumulator >= stepSeconds)
        {
            if (ui->ShowRagdoll)
            {
                if (ragdollRunning)
                    ragdoll.Step(ui->Solver);
            }
            else
            {
                ApplyClothWind(cloth, columns, windTime);
                StepParticles(cloth, ui->Solver, {0.0f, -9.81f, 0.0f}, 0.997f, 6);
                clothChanged = true;
                windTime += stepSeconds;
            }
            accumulator -= stepSeconds;
        }

        if (ui->ShowRagdoll)
        {
            ragdollRenderer.Draw(*renderer, ragdoll);
        }
        else
        {
            if (clothChanged && clothMesh)
            {
                WriteClothSurface(cloth, clothMesh->Vertices, clothMesh->Indices);
                clothMesh->UploadPositionsAndNormals();
            }
            renderer->AddMeshToRender(clothMeshResource, clothMaterialResource, Mat4::Identity);
            debugRenderer->Update(static_cast<float>(dt));
            for (const PointLight& light : renderer->PointLights)
                debugRenderer->DrawLightBulb(light.Position, light.Color);
            debugRenderer->Render(*cam);
        }
        
        renderer->Render();
        
        framebuffer->Draw();

        ui->CreateFrame(dt);
        ui->Render();

        window->Update();
        
        FrameDiagnostics::GatherFrameEnd();
    }

    ui->Cleanup();
    renderer->~Renderer();
    world->~World();
    window->Shutdown();
}
