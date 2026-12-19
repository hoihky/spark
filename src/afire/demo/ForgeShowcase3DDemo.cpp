#include "afire/demo/ForgeShowcase3DDemo.hpp"

#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/ecs/components/core/TransformComponent.hpp"
#include "afire/ecs/components/rendering/MeshComponent.hpp"
#include "afire/ecs/components/rendering/SkyComponent.hpp"
#include "afire/math/Constants.hpp"
#include "afire/math/Matrix4.hpp"
#include "afire/scene/core/GameWorld.hpp"
#include "afire/scene/mesh/Mesh.hpp"

namespace Afire {
namespace {

/**
 * Stick-figure humanoid: analytical capsules fused (not SDF extract).
 * Arms/legs offset so bind() has clear limb mass for distance skinning.
 */
constexpr const char* kForgeHumanoidScript =
        "torso = capsule(0.18, 0.7)\n"
        "head = capsule(0.12, 0.28) | move(0, 0.55, 0)\n"
        "larm = capsule(0.07, 0.55) | turn(Z, 80) | move(-0.38, 0.25, 0)\n"
        "rarm = capsule(0.07, 0.55) | turn(Z, -80) | move(0.38, 0.25, 0)\n"
        "lleg = capsule(0.08, 0.7) | move(-0.12, -0.65, 0)\n"
        "rleg = capsule(0.08, 0.7) | move(0.12, -0.65, 0)\n"
        "body = torso | fuse(head) | fuse(larm) | fuse(rarm) | fuse(lleg) | fuse(rleg)\n"
        "body = body | coat(\"skin\", color=(0.92, 0.62, 0.45), metal=0.0, rough=0.55)\n"
        "arm = humanoid()\n"
        "skinned = bind(body, arm, method=\"distance\", radius=0.28)\n"
        "idle = clip(\"Idle\", 30, {\n"
        "  0: pose(arm, {}),\n"
        "  15: pose(arm, {Spine: (0, 18, 0), LeftUpperArm: (0, 0, 55), RightUpperArm: (0, 0, -55)}),\n"
        "  30: pose(arm, {})\n"
        "})\n"
        "export_skinned(skinned, arm, clips=[idle], \"forge/demo_humanoid\")\n";

/** Painted flange: Manifold carve + allowlisted albedo embed. */
constexpr const char* kForgeFlangeScript =
        "plate = box(1.2, 0.15, 0.8)\n"
        "  | uv_box()\n"
        "  | coat(\"steel\", color=(0.85, 0.88, 0.92), metal=0.7, rough=0.35)\n"
        "  | paint(\"textures/forest_texture.png\")\n"
        "  | carve(cyl(0.18, 0.5))\n"
        "  | carve(cyl(0.08, 0.5), at=[(-0.4,-0.2,0), (-0.4,0.2,0), (0.4,-0.2,0), (0.4,0.2,0)])\n"
        "export(plate, \"forge/demo_flange\")\n";

}  // namespace

void ForgeShowcase3DDemo::Load(GameWorld& world, IEngineContext& /*context*/) {
    roots.Clear();
    spawned = false;
    camera = FlyCamera{};
    camera.position = {0.0F, 1.2F, 3.2F};
    camera.SnapLookAt({0.0F, 0.6F, 0.0F});

    auto skyMesh = MakeShared<Mesh>(Mesh::CreateSkySphere(1.0F, 12, 24));
    GameObject* sky = world.Entities().Create();
    sky->GetName() = Utf8String("ForgeSky");
    sky->AddComponent<TransformComponent>()->SetUniformScale(80.0F);
    sky->AddComponent<SkyComponent>(SceneSkyMode::Box)->SetTint({0.35F, 0.48F, 0.72F});
    sky->AddComponent<MeshComponent>(skyMesh, SceneMeshSlot::Custom, Vector3{0.32F, 0.42F, 0.62F});
    roots.PushBack(sky);

    auto groundMesh = MakeShared<Mesh>(Mesh::CreateGroundPlane(12.0F));
    GameObject* ground = world.Entities().Create();
    ground->GetName() = Utf8String("ForgeGround");
    ground->AddComponent<TransformComponent>();
    ground->AddComponent<MeshComponent>(groundMesh, SceneMeshSlot::GroundPlane, Vector3{0.28F, 0.30F, 0.28F});
    roots.PushBack(ground);

    ForgeBuildResult humanoid = forge.BuildFromScript(
            world, kForgeHumanoidScript, "forge/demo_humanoid", ForgeBuildFlags::Spawn);
    spawned = humanoid.ok && humanoid.spawned != nullptr;
    if (humanoid.spawned != nullptr) {
        roots.PushBack(humanoid.spawned);
        if (auto* tr = humanoid.spawned->GetComponent<TransformComponent>()) {
            tr->SetTranslation(Vector3{0.0F, 1.05F, 0.0F});
        }
    }

    ForgeBuildResult flange = forge.BuildFromScript(
            world, kForgeFlangeScript, "forge/demo_flange", ForgeBuildFlags::Spawn);
    if (flange.ok && flange.spawned != nullptr) {
        roots.PushBack(flange.spawned);
        if (auto* tr = flange.spawned->GetComponent<TransformComponent>()) {
            tr->SetTranslation(Vector3{1.6F, 0.35F, 0.0F});
        }
    }

    helpHud.Mount(world, "AfireForge");
    helpHud.SetDetail(
            spawned ? "Humanoid Idle + painted Manifold flange."
                    : "Forge build failed — see diagnostics / tests/forge.");
    helpHud.SetControlHints(DemoHelpHud::Footer3D());
}

void ForgeShowcase3DDemo::Unload(GameWorld& world) {
    helpHud.Unmount(world);
    for (std::size_t i = 0; i < roots.GetSize(); ++i) {
        if (roots[i] != nullptr) {
            world.DestroyGameObject(roots[i]);
        }
    }
    roots.Clear();
    spawned = false;
}

void ForgeShowcase3DDemo::Simulate(
        const FrameTiming& /*timing*/,
        IEngineContext& /*context*/,
        GameWorld& /*world*/,
        Scene& /*scene*/) {}

void ForgeShowcase3DDemo::Render(Scene& scene, GameWorld& world, IEngineContext& context) {
    int fbW = 0;
    int fbH = 0;
    context.GetFramebufferSize(fbW, fbH);
    const float aspect = (fbH > 0) ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0F;
    const Matrix4 proj = Matrix4::PerspectiveVulkan(DegreesToRadians(60.0F), aspect, 0.1F, 320.0F);
    const Matrix4 view = camera.ViewMatrix();
    const Matrix4 viewProj = proj * view;

    LitSceneSubmitOptions opts{};
    opts.WithDirectionalLight(Vector3{0.32F, 0.86F, 0.35F}.Normalized(), {1.0F, 0.96F, 0.92F}, 1.05F)
            .WithAmbient({0.18F, 0.20F, 0.24F})
            .WithSceneForCulling(&scene);
    DemoSubmitLitSceneWithHud(world, context, viewProj, camera.position, opts, helpHud);
}

}  // namespace Afire
