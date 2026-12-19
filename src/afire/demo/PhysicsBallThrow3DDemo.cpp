#include "afire/demo/PhysicsBallThrow3DDemo.hpp"

#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/ui/factory/ControlDesc.hpp"
#include "afire/ui/factory/IUiControlsFactory.hpp"
#include "afire/ui/runtime/IUiBackend.hpp"

namespace Afire {

void PhysicsBallThrow3DDemo::Load(Afire::GameWorld& w, Afire::IEngineContext& context)
{
        roots.Clear();
        cubeObjects.Clear();
        cubeRubber.Clear();
        ballRb = nullptr;
        ballTr = nullptr;
        pendulumBobRb = nullptr;

        skyMesh = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("PhysBallSky"));
        *skyMesh = Afire::Mesh::CreateSkySphere(1.0F, 16, 32);
        groundMesh = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("PhysBallGround"));
        *groundMesh = Afire::Mesh::CreateGroundPlane(Afire::kSceneGroundHalfExtent);
        cubeMesh = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("PhysBallCube"));
        *cubeMesh = Afire::Mesh::CreateUnitCube();
        ballMesh = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("PhysBallSphere"));
        /** ~Regulation basketball radius (~0.12 m) in world units. */
        constexpr float kBallRadius = 0.12F;
        *ballMesh = Afire::Mesh::CreateSkySphere(kBallRadius, 10, 20);

        Afire::GameObject* sky = w.Entities().Create();
        sky->GetName() = Afire::Utf8String("PhysBallSky");
        Afire::TransformComponent* skyTr = sky->AddComponent<Afire::TransformComponent>();
        skyTr->SetUniformScale(96.0F);
        Afire::SkyComponent* skyComp = sky->AddComponent<Afire::SkyComponent>(Afire::SceneSkyMode::Box);
        skyComp->SetTint({0.42F, 0.58F, 0.92F});
        sky->AddComponent<Afire::MeshComponent>(skyMesh, Afire::SceneMeshSlot::Custom, Afire::Vector3{0.35F, 0.48F, 0.72F});
        roots.PushBack(sky);

        Afire::GameObject* ground = w.Entities().Create();
        ground->GetName() = Afire::Utf8String("PhysBallGround");
        ground->AddComponent<Afire::TransformComponent>();
        ground->AddComponent<Afire::MeshComponent>(
                groundMesh, Afire::SceneMeshSlot::GroundPlane, Afire::Vector3{0.45F, 0.5F, 0.42F});
        {
            const float hx = Afire::kSceneGroundHalfExtent;
            const float hy = 0.18F;
            ground->AddComponent<Afire::BoxCollider3DComponent>(Afire::Vector3{hx, hy, hx}, Afire::Vector3{0.0F, hy, 0.0F});
            ground->AddComponent<Afire::Rigidbody3DComponent>(Afire::RigidbodyBodyType3D::Static, 1.0F);
            /** Restitution third arg: solver uses <c>e = rb * √(e_ball·e_surface)</c>; keep floor in sport-court range. */
            ground->AddComponent<Afire::PhysicsMaterial3DComponent>(0.62F, 0.48F, 0.58F);
        }
        roots.PushBack(ground);

        struct CubeDef {
            float x, z;
        };
        static constexpr CubeDef kCubes[] = {
                {-6.0F, 4.0F},
                {2.5F, -5.0F},
                {-3.0F, -6.5F},
                {7.0F, 2.0F},
                {0.0F, 8.0F},
                {-8.0F, -3.0F},
        };
        std::size_t cubeIndex = 0;
        for (const CubeDef& c : kCubes) {
            Afire::GameObject* box = w.Entities().Create();
            box->GetName() = Afire::Utf8String("PhysBallBox");
            Afire::TransformComponent* tr = box->AddComponent<Afire::TransformComponent>();
            tr->SetTranslation({c.x, 1.0F, c.z});
            tr->SetUniformScale(1.0F);
            box->AddComponent<Afire::MeshComponent>(
                    cubeMesh, Afire::SceneMeshSlot::UnitCube, Afire::Vector3{0.72F, 0.58F, 0.42F});
            box->AddComponent<Afire::BoxCollider3DComponent>(Afire::Vector3{1.0F, 1.0F, 1.0F}, Afire::Vector3::Zero);
            box->AddComponent<Afire::Rigidbody3DComponent>(Afire::RigidbodyBodyType3D::Static, 1.0F);
            const bool rubber = (cubeIndex % 3U == 1U);
            if (rubber) {
                box->AddComponent<Afire::PhysicsMaterial3DComponent>(0.38F, 0.28F, 0.88F);
            } else {
                box->AddComponent<Afire::PhysicsMaterial3DComponent>(0.58F, 0.42F, 0.34F);
            }
            cubeObjects.PushBack(box);
            cubeRubber.PushBack(rubber);
            roots.PushBack(box);
            ++cubeIndex;
        }

        Afire::GameObject* ball = w.Entities().Create();
        ball->GetName() = Afire::Utf8String("PhysBall");
        ballTr = ball->AddComponent<Afire::TransformComponent>();
        ballTr->SetTranslation({0.0F, 1.25F, 2.0F});
        ball->AddComponent<Afire::MeshComponent>(ballMesh, Afire::SceneMeshSlot::Custom, Afire::Vector3{0.92F, 0.35F, 0.18F});
        ball->AddComponent<Afire::SphereCollider3DComponent>(kBallRadius, Afire::Vector3::Zero);
        ballRb = ball->AddComponent<Afire::Rigidbody3DComponent>(Afire::RigidbodyBodyType3D::Dynamic, 1.0F);
        /** Use 1 so pair restitution is <c>√(e_ball_mat · e_surface)</c> (see <c>PairRestitution</c> in PhysicsWorld3D). */
        ballRb->SetRestitution(1.0F);
        ballRb->SetInverseMass(1.0F / 0.62F);
        ballRb->SetLinearDamping(0.004F);
        ballRb->SetAngularDamping(0.06F);
        ballRb->SetVelocity(Afire::Vector3::Zero);
        ballRb->SetAngularVelocity(Afire::Vector3::Zero);
        ball->AddComponent<Afire::PhysicsMaterial3DComponent>(0.48F, 0.38F, 0.86F);
        roots.PushBack(ball);

        {
            constexpr float kPendRadius = 0.11F;
            constexpr float kPendRestLength = 2.1F;
            Afire::GameObject* anchor = w.Entities().Create();
            anchor->GetName() = Afire::Utf8String("PhysBallPendulumAnchor");
            Afire::TransformComponent* anchorTr = anchor->AddComponent<Afire::TransformComponent>();
            anchorTr->SetTranslation({-5.5F, 4.8F, -2.5F});
            anchor->AddComponent<Afire::MeshComponent>(
                    cubeMesh, Afire::SceneMeshSlot::UnitCube, Afire::Vector3{0.35F, 0.38F, 0.42F});
            anchor->AddComponent<Afire::SphereCollider3DComponent>(kPendRadius, Afire::Vector3::Zero);
            anchor->AddComponent<Afire::Rigidbody3DComponent>(Afire::RigidbodyBodyType3D::Static, 1.0F);
            roots.PushBack(anchor);

            Afire::GameObject* bob = w.Entities().Create();
            bob->GetName() = Afire::Utf8String("PhysBallPendulumBob");
            Afire::TransformComponent* bobTr = bob->AddComponent<Afire::TransformComponent>();
            bobTr->SetTranslation({-5.5F, 4.8F - kPendRestLength, -2.5F});
            bob->AddComponent<Afire::MeshComponent>(
                    ballMesh, Afire::SceneMeshSlot::Custom, Afire::Vector3{0.88F, 0.55F, 0.2F});
            bob->AddComponent<Afire::SphereCollider3DComponent>(kPendRadius, Afire::Vector3::Zero);
            pendulumBobRb = bob->AddComponent<Afire::Rigidbody3DComponent>(Afire::RigidbodyBodyType3D::Dynamic, 1.0F);
            pendulumBobRb->SetInverseMass(1.0F / 0.35F);
            pendulumBobRb->SetLinearDamping(0.01F);
            Afire::SpringJoint3DComponent* spring = bob->AddComponent<Afire::SpringJoint3DComponent>(anchor, kPendRestLength);
            spring->SetSpringStiffness(38.0F);
            spring->SetDamping(3.8F);
            roots.PushBack(bob);
        }

        Afire::GameObject* light = w.Entities().Create();
        light->GetName() = Afire::Utf8String("PhysBallSun");
        Afire::TransformComponent* ltr = light->AddComponent<Afire::TransformComponent>();
        ltr->SetTranslation({18.0F, 28.0F, 14.0F});
        Afire::PointLightComponent* pl = light->AddComponent<Afire::PointLightComponent>();
        pl->SetRange(120.0F);
        pl->SetColor({1.0F, 0.97F, 0.88F});
        pl->SetIntensity(2.4F);
        pl->SetCastsShadow(true);
        roots.PushBack(light);

        helpHud.Mount(w, "Physics ball throw");
        helpHud.SetControlHints(
                "panel right · LMB throw · R reset · SpringJoint3D pendulum left · WASD+mouse · F1");

        BuildRetainedUi(w);
        ApplyTuningFromGui();

        camera.position = {0.0F, 2.1F, 10.0F};
        camera.SnapLookAt({0.0F, 1.0F, 0.0F});
        camera.moveSpeed = 5.5F;
        camera.mouseSensitivity = 0.12F;

        MountUiFont(w);
        context.GetInput().SetCursorCaptured(false);
    }

void PhysicsBallThrow3DDemo::Unload(Afire::GameWorld& w)
{
        helpHud.Unmount(w);
        for (std::size_t i = 0; i < roots.GetSize(); ++i) {
            if (roots[i] != nullptr) {
                w.DestroyGameObject(roots[i]);
            }
        }
        roots.Clear();
        cubeObjects.Clear();
        cubeRubber.Clear();
        ballRb = nullptr;
        ballTr = nullptr;
        pendulumBobRb = nullptr;
        uiCanvas = nullptr;
        uiRoot = nullptr;
    }

void PhysicsBallThrow3DDemo::Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context, Afire::GameWorld& world)
{
        const float dt = timing.deltaTimeSeconds;
        ApplyTuningFromGui();
        Afire::IInput& in = context.GetInput();
        if (in.IsKeyPressedThisFrame(GLFW_KEY_F1)) {
            in.SetCursorCaptured(!in.IsCursorCaptured());
        }
        if (in.IsCursorCaptured() && timing.frameIndex > 0U) {
            camera.AddLook(in.GetMouseDeltaX(), in.GetMouseDeltaY());
        }
        camera.ProcessMovement(in, dt);

        if (ballRb != nullptr && ballTr != nullptr) {
            if (in.IsMouseButtonPressedThisFrame(0)) {
                const Afire::Vector3 dir = camera.Forward().Normalized();
                const Afire::Vector3 spawn = camera.position + dir * 0.55F;
                ballTr->SetTranslation(spawn);
                /** Small upward component (m/s) for a natural arc; scales slightly with throw speed. */
                const float upKick = 0.35F + guiThrow * 0.06F;
                ballRb->SetAngularVelocity(Afire::Vector3::Zero);
                ballRb->SetVelocity(dir * guiThrow + Afire::Vector3::UnitY * upKick);
                DemoPlayProceduralClip(context, DemoSfx::ClipPhysicsThrow(), 1.0F);
            }
            if (in.IsKeyPressedThisFrame(GLFW_KEY_R)) {
                ballTr->SetTranslation({0.0F, 1.25F, 2.0F});
                ballRb->SetVelocity(Afire::Vector3::Zero);
                ballRb->SetAngularVelocity(Afire::Vector3::Zero);
                DemoPlayProceduralClip(context, DemoSfx::ClipPhysicsThrow(), 0.55F);
            }
        }

        Afire::Vector3 ballVelBeforeStep = Afire::Vector3::Zero;
        if (ballRb != nullptr) {
            ballVelBeforeStep = ballRb->GetVelocity();
        }

        PhysicsWorld3DSettings& phys = physics.GetWorld3D().GetSettings();
        phys.gravityY = guiGravityY;
        phys.maxFallSpeed = 130.0F;
        phys.resolveIterations = 10;
        phys.substeps = 3;
        phys.jointIterations = 8;
        /** Impulses are first-iter only in the solver; Baumgarte here fights clean bouncing. */
        phys.baumgarteContactBias = 0.0F;
        world.Physics(physics).Simulate3D(timing);

        if (ballRb != nullptr) {
            const Afire::Vector3 va = ballRb->GetVelocity();
            const float prevY = ballVelBeforeStep.y;
            const float deltaY = va.y - prevY;
            if (prevY < -2.2F && deltaY > 2.8F) {
                DemoPlayProceduralClip(context, DemoSfx::ClipPhysicsBounce(), 0.88F);
            }
        }

        Afire::Vector3 v{};
        if (ballRb != nullptr) {
            v = ballRb->GetVelocity();
        }
        helpHud.SetDetail(
                std::format("Ball v ({:.1f},{:.1f},{:.1f}) m/s", v.x, v.y, v.z).c_str());
        helpHud.Update(timing, context);
    }

void PhysicsBallThrow3DDemo::Render(Afire::Scene& scene, Afire::GameWorld& world, Afire::IEngineContext& context)
{
        int fbW = 0;
        int fbH = 0;
        context.GetFramebufferSize(fbW, fbH);
        const float aspect = (fbH > 0) ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0F;
        const Afire::Matrix4 proj =
                Afire::Matrix4::PerspectiveVulkan(Afire::DegreesToRadians(60.0F), aspect, 0.1F, 320.0F);
        const Afire::Matrix4 view = camera.ViewMatrix();
        const Afire::Matrix4 viewProj = proj * view;

        Afire::LitSceneSubmitOptions opts{};
        opts.WithDirectionalLight(
                        Afire::Vector3{0.35F, 0.88F, 0.32F}.Normalized(),
                        {1.0F, 0.96F, 0.9F},
                        0.95F)
                .WithAmbient({0.09F, 0.11F, 0.14F})
                .WithSceneForCulling(&scene);
        DemoSubmitLitSceneWithHud(world, context, viewProj, camera.position, opts, helpHud);
    }

namespace {

void BindFloatField(void* userData, const float value) {
    if (userData != nullptr) {
        *static_cast<float*>(userData) = value;
    }
}

Ui::UiFloatCallback MakeFloatBinding(float* field) {
    Ui::UiFloatCallback callback{};
    callback.fn = &BindFloatField;
    callback.userData = field;
    return callback;
}

void AddSlider(
        Ui::IUiElement& parent,
        Ui::IUiControlsFactory& factory,
        const char* id,
        const char* label,
        float* valueField,
        const float minValue,
        const float maxValue) {
    Ui::SliderDesc desc{};
    desc.id = Utf8String(id);
    desc.label = Utf8String(label);
    desc.value = *valueField;
    desc.minValue = minValue;
    desc.maxValue = maxValue;
    auto slider = factory.CreateSlider(desc);
    slider->SetOnChanged(MakeFloatBinding(valueField));
    AdoptUiChild(parent, MoveTemp(slider));
}

}  // namespace

void PhysicsBallThrow3DDemo::BuildRetainedUi(Afire::GameWorld& world) {
    if (uiRoot != nullptr) {
        world.DestroyGameObject(uiRoot);
        uiRoot = nullptr;
        uiCanvas = nullptr;
    }
    uiRoot = world.Entities().Create();
    uiRoot->GetName() = Afire::Utf8String("PhysBallUi");
    uiCanvas = uiRoot->AddComponent<UiCanvasComponent>();
    uiCanvas->SetSortOrder(100);
    uiCanvas->SetTheme(Ui::UiTheme::ClassicMint());
    roots.PushBack(uiRoot);

    Ui::IUiControlsFactory& factory = Ui::UiSystem::Get().GetActiveBackendPtr()->GetControlsFactory();

    Ui::PanelDesc panelDesc{};
    panelDesc.id = Utf8String("phys_tune");
    panelDesc.title = Utf8String("Physics tuning");
    panelDesc.width = DemoGui::kDemoSidePanelWidth;
    panelDesc.height = 420.0F;
    panelDesc.anchorRight = true;
    panelDesc.edgeMargin = 12.0F;
    auto panel = factory.CreatePanel(panelDesc);

    Ui::LabelDesc helpDesc{};
    helpDesc.id = Utf8String("help");
    helpDesc.text = Utf8String("F1 toggles mouse capture. Sliders use SI units.");
    helpDesc.muted = true;
    AdoptUiChild(*panel, factory.CreateLabel(helpDesc));

    Ui::SeparatorDesc sepDesc{};
    sepDesc.id = Utf8String("sep");
    AdoptUiChild(*panel, factory.CreateSeparator(sepDesc));

    Ui::ScrollPanelDesc scrollDesc{};
    scrollDesc.id = Utf8String("phys_scroll");
    scrollDesc.height = 220.0F;
    auto scrollPanel = factory.CreateScrollPanel(scrollDesc);

    AddSlider(*scrollPanel, factory, "grav", "Gravity Y (m/s²)", &guiGravityY, -18.0F, -4.0F);
    AddSlider(*scrollPanel, factory, "mass", "Ball mass (kg)", &guiBallMass, 0.2F, 8.0F);
    AddSlider(*scrollPanel, factory, "throw", "Throw speed (m/s)", &guiThrow, 3.0F, 28.0F);
    AddSlider(*scrollPanel, factory, "bounce", "Cube bounciness", &guiCubeBounce, 0.0F, 1.0F);
    AddSlider(*scrollPanel, factory, "cmass", "Cube mass (kg)", &guiCubeMass, 40.0F, 220.0F);
    AdoptUiChild(*panel, MoveTemp(scrollPanel));

    uiCanvas->SetRoot(MoveTemp(panel));
}

void PhysicsBallThrow3DDemo::ApplyTuningFromGui() noexcept
{
        if (ballRb != nullptr) {
            ballRb->SetInverseMass(1.0F / (std::max)(0.08F, guiBallMass));
        }
        ApplyCubeBounciness(guiCubeBounce);
        ApplyCubeMassScale(guiCubeMass);
    }

void PhysicsBallThrow3DDemo::ApplyCubeBounciness(const float tIn) noexcept
{
        const float t = std::clamp(tIn, 0.0F, 1.0F);
        for (std::size_t i = 0; i < cubeObjects.GetSize(); ++i) {
            Afire::GameObject* go = cubeObjects[i];
            if (go == nullptr) {
                continue;
            }
            auto* mat = go->GetComponent<Afire::PhysicsMaterial3DComponent>();
            if (mat == nullptr) {
                continue;
            }
            const bool rubber = (i < cubeRubber.GetSize()) && cubeRubber[i];
            if (rubber) {
                mat->SetRestitution(std::clamp(0.52F + t * 0.44F, 0.0F, 1.0F));
            } else {
                mat->SetRestitution(std::clamp(0.22F + t * 0.46F, 0.0F, 1.0F));
            }
        }
    }

void PhysicsBallThrow3DDemo::ApplyCubeMassScale(const float massKg) noexcept
{
        constexpr float kRefKg = 95.0F;
        const float ratio = (std::max)(15.0F, massKg) / kRefKg;
        const float s = std::clamp(std::cbrt(ratio), 0.86F, 1.18F);
        for (std::size_t i = 0; i < cubeObjects.GetSize(); ++i) {
            if (Afire::GameObject* go = cubeObjects[i]) {
                if (Afire::TransformComponent* tr = go->GetComponent<Afire::TransformComponent>()) {
                    tr->SetUniformScale(s);
                }
            }
        }
    }
}  // namespace Afire
