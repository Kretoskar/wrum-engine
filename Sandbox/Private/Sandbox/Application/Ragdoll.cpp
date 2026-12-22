#include "PCH.h"
#include "Ragdoll.h"

#include <cmath>
#include "WrumCore/Rendering/Renderer.h"
#include "WrumCore/ResourceHandling/ResourceManager.h"

using namespace Wrum;

namespace
{
    constexpr float FloorY = 1.1f;

    enum Joint : u32
    {
        Head, Back,
        LeftShoulder, RightShoulder, LeftHip, RightHip,
        LeftElbow, RightElbow, LeftHand, RightHand,
        LeftKnee, RightKnee, LeftFoot, RightFoot,
        JointCount
    };

    struct JointDefinition
    {
        Vec3 Offset;
        float InvMass;
        float Radius;
    };

    // Positions relative to the platform. The back is out of the shoulder/hip
    // plane so the torso resists twisting even with distance constraints alone.
    const JointDefinition Pose[] = {
        {{ 0.00f, 2.15f,  0.02f}, 0.25f, 0.135f}, // head
        {{ 0.00f, 1.70f, -0.11f}, 0.20f, 0.035f}, // back
        {{-0.21f, 1.91f,  0.00f}, 0.20f, 0.115f}, // shoulders
        {{ 0.21f, 1.91f,  0.00f}, 0.20f, 0.115f},
        {{-0.12f, 1.37f,  0.00f}, 0.15f, 0.115f}, // hips
        {{ 0.12f, 1.37f,  0.00f}, 0.15f, 0.115f},
        {{-0.46f, 1.71f, -0.04f}, 0.50f, 0.070f}, // elbows
        {{ 0.46f, 1.71f, -0.04f}, 0.50f, 0.070f},
        {{-0.67f, 1.54f,  0.12f}, 1.00f, 0.080f}, // hands
        {{ 0.67f, 1.54f,  0.12f}, 1.00f, 0.080f},
        {{-0.16f, 0.96f,  0.09f}, 0.25f, 0.085f}, // knees
        {{ 0.16f, 0.96f,  0.09f}, 0.25f, 0.085f},
        {{-0.20f, 0.54f,  0.00f}, 0.50f, 0.095f}, // feet
        {{ 0.20f, 0.54f,  0.00f}, 0.50f, 0.095f}
    };
    static_assert(std::size(Pose) == JointCount);

    struct Link
    {
        Joint A, B;
        float Compliance = 0.0f;
    };

    constexpr Link Links[] = {
        {LeftShoulder, RightShoulder}, {LeftHip, RightHip},
        {LeftShoulder, LeftHip}, {RightShoulder, RightHip},
        {LeftShoulder, RightHip}, {RightShoulder, LeftHip},
        {Back, LeftShoulder}, {Back, RightShoulder}, {Back, LeftHip}, {Back, RightHip},
        {Head, LeftShoulder}, {Head, RightShoulder}, {Head, Back, 0.00001f},
        {LeftShoulder, LeftElbow}, {LeftElbow, LeftHand},
        {RightShoulder, RightElbow}, {RightElbow, RightHand},
        {LeftHip, LeftKnee}, {LeftKnee, LeftFoot},
        {RightHip, RightKnee}, {RightKnee, RightFoot},
        // Soft spans resist folding double while leaving elbows and knees free to bend.
        {LeftShoulder, LeftHand, 0.005f}, {RightShoulder, RightHand, 0.005f},
        {LeftHip, LeftFoot, 0.002f}, {RightHip, RightFoot, 0.002f},
        {RightHip, LeftKnee, 0.003f}, {LeftHip, RightKnee, 0.003f},
        {LeftShoulder, LeftKnee, 0.004f}, {RightShoulder, RightKnee, 0.004f},
        {LeftShoulder, RightElbow, 0.012f}, {RightShoulder, LeftElbow, 0.012f},
        {LeftShoulder, RightHand, 0.028f}, {RightShoulder, LeftHand, 0.028f}
    };
}

Sandbox::Ragdoll::Ragdoll(ArenaAllocator& arena, float stepSeconds)
    : Body(CreateParticleSystem(arena, JointCount, std::size(Links), stepSeconds))
{
    Reset();
    for (const Link& link : Links)
    {
        const float length = (Pose[link.A].Offset - Pose[link.B].Offset).Len();
        AddDistance(Body, link.A, link.B, length, link.Compliance);
    }
    ASSERT_MSG(Body.DistanceCount == std::size(Links), "Incomplete ragdoll")
}

void Sandbox::Ragdoll::Reset()
{
    for (u32 i = 0; i < JointCount; ++i)
        Body.Particles[i] = {Pose[i].Offset + Vec3{0.0f, FloorY, 0.0f}, Pose[i].InvMass};

    // Break symmetry on release so the straight legs don't balance indefinitely.
    Body.Particles[LeftShoulder].Velocity = {1.8f, 0.0f, -2.4f};
}

void Sandbox::Ragdoll::Toss()
{
    // Give a grounded body more lift and steer repeated tosses back over the platform.
    const Vec3 hips = (Body.Particles[LeftHip].Position + Body.Particles[RightHip].Position) * 0.5f;
    const float lift = (std::clamp)(4.0f - 2.25f * (hips.y - FloorY), 0.0f, 3.5f);
    for (u32 i = 0; i < JointCount; ++i)
        Body.Particles[i].Velocity += Vec3{-hips.x, lift, -hips.z};
    Body.Particles[RightHip].Velocity += {-1.0f, 2.5f, 1.5f};
}

void Sandbox::Ragdoll::Step(ParticleSolver solver)
{
    StepParticles(Body, solver, {0.0f, -9.81f, 0.0f}, 0.998f, 10);
    // Keep the joint spheres apart, especially the knees and feet on landing.
    for (u32 i = 0; i < JointCount; ++i)
    {
        PhysicsParticle& a = Body.Particles[i];
        for (u32 j = 0; j < i; ++j)
        {
            PhysicsParticle& b = Body.Particles[j];
            const Vec3 delta = a.Position - b.Position;
            const float distance = Pose[i].Radius + Pose[j].Radius;
            if (delta.LenSq() >= distance * distance)
                continue;

            const float length = std::sqrt(delta.LenSq());
            const Vec3 normal = length > 1e-6f ? delta * (1.0f / length) : Vec3::GlobalRight;
            const float weight = 1.0f / (a.InvMass + b.InvMass);
            const Vec3 correction = normal * ((distance - length) * weight);
            a.Position += correction * a.InvMass;
            b.Position -= correction * b.InvMass;
            const float closing = (std::min)(0.0f, Vec3::Dot(a.Velocity - b.Velocity, normal));
            a.Velocity -= normal * (closing * weight * a.InvMass);
            b.Velocity += normal * (closing * weight * b.InvMass);
        }
    }

    for (u32 i = 0; i < JointCount; ++i)
    {
        PhysicsParticle& p = Body.Particles[i];
        const float contactY = FloorY + Pose[i].Radius;
        if (p.Position.y >= contactY)
            continue;

        p.Position.y = contactY;
        // Limit sliding friction by the normal impulse, so a glancing hit can slide.
        if (p.Velocity.y < 0.0f)
        {
            const float speed = std::sqrt(p.Velocity.x * p.Velocity.x + p.Velocity.z * p.Velocity.z);
            const float friction = (std::min)(1.0f, -0.65f * p.Velocity.y / (speed + 1e-6f));
            p.Velocity.y = 0.0f;
            p.Position -= p.Velocity * (friction * Body.StepSeconds);
            p.Velocity = p.Velocity * (1.0f - friction);
        }
    }
}

Sandbox::RagdollRenderer::RagdollRenderer(ResourceManager& resources, ResourceID shader)
{
    const auto primitive = [&](PrimitiveType type, Vec3 color)
    {
        const ResourceID id = resources.MakePrimitiveMeshResource(type, color);
        resources.LoadPrimitiveMesh(id);
        return id;
    };

    _material = resources.MakeMaterialResource(shader);
    _shell = primitive(PrimitiveType::Sphere, {0.90f, 0.94f, 0.98f});
    _joint = primitive(PrimitiveType::Sphere, {0.13f, 0.18f, 0.26f});
    _accent = primitive(PrimitiveType::Sphere, {1.0f, 0.51f, 0.10f});

    const ResourceID floorShader = resources.MakeShaderResource("shaders/pbr.vert", "shaders/ragdollFloor.frag");
    _floorShader = resources.LoadShader(floorShader);
    _floorMaterial = resources.MakeMaterialResource(floorShader);
    _floor = primitive(PrimitiveType::Plane, {0.26f, 0.32f, 0.41f});
}

void Sandbox::RagdollRenderer::Draw(Renderer& renderer, const Ragdoll& ragdoll) const
{
    const PhysicsParticle* p = ragdoll.Body.Particles;
    const auto draw = [&](ResourceID mesh, Vec3 center, Vec3 size, Mat4 rotation = {})
    {
        rotation.SetPosition(center);
        renderer.AddMeshToRender(mesh, _material, rotation * Mat4::Scaled(Mat4::Identity, size));
    };
    const auto limb = [&](Vec3 a, Vec3 b, float width, ResourceID mesh)
    {
        const Vec3 axis = b - a;
        draw(mesh, (a + b) * 0.5f, {width, axis.Len() + 0.04f, width},
             Quat::FromTo(Vec3::GlobalUp, axis).ToMat4());
    };

    // Project the same spheres used for collision onto the platform.
    static_assert(JointCount <= 16);
    _floorShader->SetUniform1i("contactCount", JointCount);
    for (u32 i = 0; i < JointCount; ++i)
    {
        const Vec3 center = p[i].Position;
        _floorShader->SetUniform4f("contacts[" + std::to_string(i) + "]",
                                  center.x, center.y, center.z, Pose[i].Radius);
    }
    renderer.AddMeshToRender(_floor, _floorMaterial,
        Mat4::Scaled(Mat4::FromPosition({0.0f, FloorY, 0.0f}), {20.0f, 1.0f, 20.0f}));

    for (u32 i = LeftShoulder; i < JointCount; ++i)
    {
        const float diameter = 2.0f * (i <= RightHip ? 0.08f : Pose[i].Radius);
        draw(_joint, p[i].Position, {diameter, diameter, diameter});
    }

    // Build the local chest frame from the simulated shoulders and hips.
    const Vec3 shoulders = (p[LeftShoulder].Position + p[RightShoulder].Position) * 0.5f;
    const Vec3 hips = (p[LeftHip].Position + p[RightHip].Position) * 0.5f;
    const Vec3 right = (p[RightShoulder].Position - p[LeftShoulder].Position).Normalized();
    const Vec3 front = Vec3::Cross(right, shoulders - hips).Normalized();
    const Vec3 up = Vec3::Cross(front, right);
    const Mat4 torso(right.x, right.y, right.z, 0, up.x, up.y, up.z, 0,
                     front.x, front.y, front.z, 0, 0, 0, 0, 1);
    draw(_accent, shoulders - up * 0.12f, {0.47f, 0.41f, 0.26f}, torso);
    draw(_joint, hips + up * 0.19f, {0.30f, 0.34f, 0.21f}, torso);
    draw(_shell, hips + up * 0.03f, {0.38f, 0.24f, 0.23f}, torso);

    const Vec3 head = p[Head].Position;
    limb(shoulders, head, 0.13f, _joint);
    draw(_shell, head, {0.26f, 0.27f, 0.25f}, torso);
    draw(_joint, head + front * 0.076f, {0.235f, 0.115f, 0.13f}, torso);

    for (u32 side = 0; side < 2; ++side)
    {
        const Vec3 elbow = p[LeftElbow + side].Position;
        const Vec3 knee = p[LeftKnee + side].Position;
        limb(p[LeftShoulder + side].Position, elbow, 0.15f, _shell);
        limb(elbow, p[LeftHand + side].Position, 0.135f, _accent);
        limb(p[LeftHip + side].Position, knee, 0.19f, _shell);
        limb(knee, p[LeftFoot + side].Position, 0.16f, _shell);
    }
}
