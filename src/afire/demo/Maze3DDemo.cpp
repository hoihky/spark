#include "afire/demo/Maze3DDemo.hpp"
#include "afire/demo/DemoAssetLoad.hpp"
#include "afire/demo/DemoFoundation.hpp"
#include "afire/audio/SoundFileLoader.hpp"
#include "afire/audio/SoundEngine.hpp"
#include "afire/ecs/components/audio/SoundCueComponent.hpp"
#include "afire/scene/material/MaterialUvMap.hpp"
#include "afire/demo/ShellDemoSceneUtil.hpp"
#include "afire/scene/vfx/VfxSubsystemProcess.hpp"

namespace Afire {
namespace {

struct Maze3DCell {
    int i = 0;
    int j = 0;
};

void ShuffleMazeCells3(Array<Maze3DCell>& cells, unsigned seed) noexcept {
    for (std::size_t n = cells.GetSize(); n > 1U; --n) {
        seed = seed * 1664525U + 1013904223U;
        const std::size_t k = static_cast<std::size_t>(seed % static_cast<unsigned>(n));
        Swap(cells[k], cells[n - 1U]);
    }
}

void GenerateMazeOddGrid3(int w, int h, Array<std::uint8_t>& outCells) {
    outCells.Clear();
    const std::size_t n = static_cast<std::size_t>(w * h);
    outCells.Resize(n);
    for (std::size_t i = 0; i < n; ++i) {
        outCells[i] = 1;
    }
    static constexpr int kDirs[4][2] = {
            {0, -2},
            {0, 2},
            {-2, 0},
            {2, 0},
    };

    Array<Maze3DCell> stack;
    stack.PushBack(Maze3DCell{1, 1});
    outCells[static_cast<std::size_t>(1 * w + 1)] = 0;

    while (!stack.IsEmpty()) {
        const Maze3DCell cur = stack[stack.GetSize() - 1];
        const int x = cur.i;
        const int y = cur.j;
        int ord[4] = {0, 1, 2, 3};
        unsigned seed = static_cast<unsigned>(x * 1103515245 + y * 12345 + 7);
        for (int a = 3; a > 0; --a) {
            const int b = static_cast<int>((seed >> (a * 3)) % static_cast<unsigned>(a + 1));
            const int tmp = ord[a];
            ord[a] = ord[b];
            ord[b] = tmp;
        }

        bool advanced = false;
        for (int k = 0; k < 4; ++k) {
            const int* d = kDirs[ord[k]];
            const int nx = x + d[0];
            const int ny = y + d[1];
            if (nx < 1 || ny < 1 || nx >= w - 1 || ny >= h - 1) {
                continue;
            }
            if (outCells[static_cast<std::size_t>(ny * w + nx)] == 0) {
                continue;
            }
            const int mx = x + d[0] / 2;
            const int my = y + d[1] / 2;
            outCells[static_cast<std::size_t>(my * w + mx)] = 0;
            outCells[static_cast<std::size_t>(ny * w + nx)] = 0;
            stack.PushBack(Maze3DCell{nx, ny});
            advanced = true;
            break;
        }
        if (!advanced) {
            stack.PopBack();
        }
    }
}

void RotateAabbByQuaternion(
        const Afire::Vector3& bmin,
        const Afire::Vector3& bmax,
        const Afire::Quaternion& q,
        Afire::Vector3& outMin,
        Afire::Vector3& outMax) noexcept {
    static constexpr int kIx[8][3] = {
            {0, 0, 0},
            {1, 0, 0},
            {0, 1, 0},
            {1, 1, 0},
            {0, 0, 1},
            {1, 0, 1},
            {0, 1, 1},
            {1, 1, 1},
    };
    bool first = true;
    for (const auto& id : kIx) {
        const Afire::Vector3 c{
                id[0] ? bmax.x : bmin.x,
                id[1] ? bmax.y : bmin.y,
                id[2] ? bmax.z : bmin.z};
        const Afire::Vector3 r = q.RotateVector(c);
        if (first) {
            outMin = r;
            outMax = r;
            first = false;
        } else {
            outMin.x = std::min(outMin.x, r.x);
            outMin.y = std::min(outMin.y, r.y);
            outMin.z = std::min(outMin.z, r.z);
            outMax.x = std::max(outMax.x, r.x);
            outMax.y = std::max(outMax.y, r.y);
            outMax.z = std::max(outMax.z, r.z);
        }
    }
}

bool FindSpawnCorridorIJ(const Array<std::uint8_t>& cells, int w, int h, int& outI, int& outJ) noexcept {
    if (w > 3 && h > 3 && cells[static_cast<std::size_t>(1 * w + 1)] == 0) {
        outI = 1;
        outJ = 1;
        return true;
    }
    for (int j = 1; j < h - 1; ++j) {
        for (int i = 1; i < w - 1; ++i) {
            if (cells[static_cast<std::size_t>(j * w + i)] == 0) {
                outI = i;
                outJ = j;
                return true;
            }
        }
    }
    return false;
}

}  // namespace

void Maze3DDemo::Load(Afire::GameWorld& w, Afire::IEngineContext& context)
{
        roots.Clear();
        gemObjects.Clear();
        gemBasePositions.Clear();
        wallTorches.Clear();
        wallCount = 0;
        gemsCollected = 0;
        gemsTotal = 0;
        emissiveTorchCount = 0;
        sceneTime = 0.0F;
        playerAnimator = nullptr;
        playerCharAnimFsm = nullptr;
        patrolPathGo = nullptr;
        guardGo = nullptr;
        guardPerception = nullptr;
        useHumanAvatar = false;
        humanModelYawOffset = 0.0F;
        humanModelBindFix = Afire::Quaternion::Identity;
        characterAvatarHudName = Afire::Utf8String{};
        mazeSkyObject = nullptr;
        mazeSkyTransform = nullptr;
        mazeSkyMeshComp = nullptr;
        mazeSkyComp = nullptr;
        mazeSkyMat = nullptr;

        Array<std::uint8_t> cells;
        GenerateMazeOddGrid3(kMazeW, kMazeH, cells);

        int spawnI = 1;
        int spawnJ = 1;
        if (!FindSpawnCorridorIJ(cells, kMazeW, kMazeH, spawnI, spawnJ)) {
            spawnI = 1;
            spawnJ = 1;
        }

        skyBoxMesh = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("Maze3DSkySphere"));
        *skyBoxMesh = Afire::Mesh::CreateSkySphere(1.0F, 20, 40);
        skyEquirectTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("Maze3DSkyEquirect"));
        mazeSkyHasEquirect = false;
        Afire::Texture2D skyDecoded;
        if (Afire::Texture2D::TryLoadFromFile(AFIRE_SKY_TEXTURE_PATH, skyDecoded)) {
            *skyEquirectTex = Afire::MoveTemp(skyDecoded);
            mazeSkyHasEquirect = true;
            w.Assets().RegisterTexture(skyEquirectTex, "afire/maze3d/sky_equirect");
        } else {
            Afire::Utf8String altSky(AFIRE_ASSETS_DIR);
            altSky.AppendUtf8("/textures/sky/equirect_sky_1k.hdr");
            if (Afire::Texture2D::TryLoadFromFile(altSky.CStr(), skyDecoded)) {
                *skyEquirectTex = Afire::MoveTemp(skyDecoded);
                mazeSkyHasEquirect = true;
                w.Assets().RegisterTexture(skyEquirectTex, "afire/maze3d/sky_equirect");
            }
        }

        mazeSkyObject = w.Entities().Create();
        mazeSkyObject->GetName() = Afire::Utf8String("Maze3DSky");
        mazeSkyTransform = mazeSkyObject->AddComponent<Afire::TransformComponent>();
        mazeSkyMeshComp = mazeSkyObject->AddComponent<Afire::MeshComponent>(skyBoxMesh, Afire::Vector3::One);
        mazeSkyComp = mazeSkyObject->AddComponent<Afire::SkyComponent>(Afire::SceneSkyMode::Box);
        mazeSkyMat = mazeSkyObject->AddComponent<Afire::MaterialComponent>();
        roots.PushBack(mazeSkyObject);
        ApplyMazeSkyVisuals();

        unitCubeAsset = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("Maze3DUnitCube"));
        *unitCubeAsset = Afire::Mesh::CreateUnitCube();
        w.Assets().RegisterMesh(unitCubeAsset, "afire/maze3d/unit_cube");

        groundAsset = Afire::MakeShared<Afire::Mesh>(Afire::Utf8String("Maze3DGround"));
        *groundAsset = Afire::Mesh::CreateGroundPlane(Afire::kSceneGroundHalfExtent);
        w.Assets().RegisterMesh(groundAsset, "afire/maze3d/ground");

        wallBrickTex = Afire::MakeShared<Afire::Texture2D>(Afire::Utf8String("Maze3DWallBrick"));
        if (!DemoAssets::TryLoadWallBrickStoneTexture(*wallBrickTex)) {
            *wallBrickTex = Afire::Texture2D::CreateBrickPattern(256, 256);
            w.Assets().RegisterTexture(wallBrickTex, "afire/maze3d/wall_brick_fallback");
        } else {
            w.Assets().RegisterTexture(wallBrickTex, "afire/maze3d/wall_bricks");
        }

        Afire::GameObject* ground = w.Entities().Create();
        ground->GetName() = Afire::Utf8String("Maze3DGround");
        Afire::TransformComponent* groundTr = ground->AddComponent<Afire::TransformComponent>();
        {
            const float mazeNeedHalf =
                    0.5F * static_cast<float>(std::max(kMazeW, kMazeH)) * kCellWorld + 10.0F;
            const float gScale = std::max(1.0F, mazeNeedHalf / Afire::kSceneGroundHalfExtent);
            groundTr->SetUniformScale(gScale);
        }
        ground->AddComponent<Afire::MeshComponent>(
                groundAsset, Afire::SceneMeshSlot::GroundPlane, Afire::Vector3{0.48F, 0.52F, 0.46F});
        if (Afire::MaterialComponent* gm = ground->AddComponent<Afire::MaterialComponent>()) {
            Afire::Texture2D soilTex(Afire::Utf8String("Maze3DGroundSoilProbe"));
            if (DemoAssets::TryLoadSoilGroundTexture(soilTex)) {
                gm->SetBaseColorTexture(Afire::MakeShared<Afire::Texture2D>(Afire::MoveTemp(soilTex)));
                Afire::MaterialUvMap uv{};
                uv.uvScale = {
                        DemoAssets::ProceduralTextureSpanWorldUnits(
                                0.5F * static_cast<float>(std::max(kMazeW, kMazeH)) * kCellWorld + 10.0F)
                        / DemoAssets::kKenneyTileWorldUnitsPerRepeat,
                        DemoAssets::ProceduralTextureSpanWorldUnits(
                                0.5F * static_cast<float>(std::max(kMazeW, kMazeH)) * kCellWorld + 10.0F)
                        / DemoAssets::kKenneyTileWorldUnitsPerRepeat};
                gm->SetBaseColorUvMap(uv);
            }
            gm->SetRoughness(0.92F);
            gm->SetMetallic(0.0F);
        }
        roots.PushBack(ground);

        mazeOriginX = -0.5F * static_cast<float>(kMazeW) * kCellWorld;
        mazeOriginZ = -0.5F * static_cast<float>(kMazeH) * kCellWorld;
        const float originX = mazeOriginX;
        const float originZ = mazeOriginZ;
        const float wallScale = 0.5F * kCellWorld;
        const Afire::Vector3 wallHalf{1.0F, 1.0F, 1.0F};

        for (int j = 0; j < kMazeH; ++j) {
            for (int i = 0; i < kMazeW; ++i) {
                if (cells[static_cast<std::size_t>(j * kMazeW + i)] == 0) {
                    continue;
                }
                Afire::GameObject* g = w.Entities().Create();
                g->GetName() = Afire::Utf8String("Maze3DWall");
                Afire::TransformComponent* tr = g->AddComponent<Afire::TransformComponent>();
                const float cx = originX + (static_cast<float>(i) + 0.5F) * kCellWorld;
                const float cz = originZ + (static_cast<float>(j) + 0.5F) * kCellWorld;
                tr->SetTranslation({cx, wallScale, cz});
                tr->SetScale({wallScale, wallScale, wallScale});
                g->AddComponent<Afire::MeshComponent>(
                        unitCubeAsset, Afire::SceneMeshSlot::UnitCube, Afire::Vector3{1.0F, 1.0F, 1.0F});
                if (Afire::MaterialComponent* m = g->AddComponent<Afire::MaterialComponent>(
                            wallBrickTex, Afire::Vector3::One)) {
                    const float shade = 0.84F + 0.12F * std::sin(static_cast<float>(i) * 0.29F + static_cast<float>(j) * 0.23F);
                    m->SetTint({shade, shade * 0.97F, shade * 0.93F});
                    m->SetMetallic(0.04F + 0.03F * static_cast<float>((i + j) % 3));
                    m->SetRoughness(0.78F + 0.10F * static_cast<float>((i * 3 + j) % 5));
                    Afire::MaterialUvMap uv{};
                    uv.uvScale = {2.2F, 2.2F};
                    uv.uvOffset = {
                            0.08F * static_cast<float>((i + j) % 4),
                            0.06F * static_cast<float>((i * 2 + j) % 4)};
                    m->SetBaseColorUvMap(uv);
                }
                g->AddComponent<Afire::BoxCollider3DComponent>(wallHalf);
                roots.PushBack(g);
                ++wallCount;
            }
        }

        auto cellIsWall = [&](const int ci, const int cj) noexcept {
            if (ci < 0 || cj < 0 || ci >= kMazeW || cj >= kMazeH) {
                return true;
            }
            return cells[static_cast<std::size_t>(cj * kMazeW + ci)] != 0;
        };

        unsigned torchSeed = 0xC41A70E1U;
        /** First-trial look: ~72 sconces on a 1-in-5 floor grid; real lights capped for FPS. */
        constexpr std::size_t kMaxWallTorches = 72U;
        constexpr std::size_t kMaxLitTorches = 24U;
        std::size_t litTorchCount = 0U;
        emissiveTorchCount = 0;
        struct TorchDir {
            int di;
            int dj;
            float ox;
            float oz;
        };
        static constexpr TorchDir kTorchDirs[] = {
                {1, 0, 0.46F, 0.0F},
                {-1, 0, -0.46F, 0.0F},
                {0, 1, 0.0F, 0.46F},
                {0, -1, 0.0F, -0.46F},
        };
        for (int j = 0; j < kMazeH; ++j) {
            for (int i = 0; i < kMazeW; ++i) {
                if (cells[static_cast<std::size_t>(j * kMazeW + i)] != 0) {
                    continue;
                }
                torchSeed = torchSeed * 1664525U + 1013904223U;
                if ((torchSeed % 5U) != 0U) {
                    continue;
                }
                const std::size_t sconceCount = litTorchCount + static_cast<std::size_t>(emissiveTorchCount);
                if (sconceCount >= kMaxWallTorches) {
                    break;
                }
                for (const TorchDir& dir : kTorchDirs) {
                    if (!cellIsWall(i + dir.di, j + dir.dj)) {
                        continue;
                    }
                    const bool useRealLight = litTorchCount < kMaxLitTorches;
                    const float fx = originX + (static_cast<float>(i) + 0.5F) * kCellWorld + dir.ox * kCellWorld;
                    const float fz = originZ + (static_cast<float>(j) + 0.5F) * kCellWorld + dir.oz * kCellWorld;
                    const float phase = static_cast<float>(sconceCount) * 1.73F;
                    const float hue = 0.55F + 0.12F * std::sin(phase * 0.7F);

                    Afire::GameObject* torchGo = w.Entities().Create();
                    torchGo->GetName() = useRealLight ? Afire::Utf8String("Maze3DTorchLit")
                                                      : Afire::Utf8String("Maze3DTorchEmissive");
                    Afire::TransformComponent* torchTr = torchGo->AddComponent<Afire::TransformComponent>();
                    torchTr->SetTranslation({fx, 1.38F, fz});
                    torchTr->SetUniformScale(0.16F);
                    torchGo->AddComponent<Afire::MeshComponent>(
                            unitCubeAsset,
                            Afire::SceneMeshSlot::UnitCube,
                            Afire::Vector3{0.95F, 0.58F + hue * 0.2F, 0.22F});
                    if (Afire::MaterialComponent* tm = torchGo->AddComponent<Afire::MaterialComponent>()) {
                        const float emissiveStrength = useRealLight ? 5.5F : 7.4F;
                        tm->SetEmissive({1.0F, 0.62F + hue * 0.15F, 0.24F}, emissiveStrength);
                        tm->SetRoughness(0.28F);
                        tm->SetMetallic(0.12F);
                    }
                    if (useRealLight) {
                        Afire::PointLightComponent* torchLight = torchGo->AddComponent<Afire::PointLightComponent>(
                                Afire::Vector3{1.0F, 0.68F + hue * 0.12F, 0.32F},
                                2.9F,
                                kCellWorld * 2.1F);
                        torchLight->SetCastsShadow(false);
                        WallTorch entry{};
                        entry.light = torchLight;
                        entry.phase = phase;
                        entry.baseIntensity = 2.9F;
                        wallTorches.PushBack(entry);
                        ++litTorchCount;
                    } else {
                        ++emissiveTorchCount;
                    }
                    roots.PushBack(torchGo);
                    break;
                }
            }
            if (litTorchCount + static_cast<std::size_t>(emissiveTorchCount) >= kMaxWallTorches) {
                break;
            }
        }

        const float px = originX + (static_cast<float>(spawnI) + 0.5F) * kCellWorld;
        const float pz = originZ + (static_cast<float>(spawnJ) + 0.5F) * kCellWorld;

        playerGo = w.Entities().Create();
        playerGo->GetName() = Afire::Utf8String("Maze3DPlayer");
        playerTr = playerGo->AddComponent<Afire::TransformComponent>();
        playerTr->SetTranslation({px, 0.0F, pz});
        constexpr float kTorsoSphereRadius = 0.34F;
        constexpr float kTorsoSphereCenterY = 0.92F;
        playerGo->AddComponent<Afire::SphereCollider3DComponent>(
                kTorsoSphereRadius, Afire::Vector3{0.0F, kTorsoSphereCenterY, 0.0F});
        playerRb = playerGo->AddComponent<Afire::Rigidbody3DComponent>(Afire::RigidbodyBodyType3D::Dynamic, 1.0F);
        playerRb->SetVelocity(Afire::Vector3::Zero);
        playerGo->AddComponent<Afire::SoundCueComponent>();

        Afire::Utf8String cesiumPath(AFIRE_ASSETS_DIR);
        cesiumPath.AppendUtf8("/models/CesiumMan.glb");
        Afire::SkinnedGltfAsset humanAsset = w.Assets().LoadSkinnedGltf(cesiumPath.CStr());
        const bool loadedCesium = humanAsset.mesh && humanAsset.skeleton;
        if (!loadedCesium) {
            Afire::Utf8String foxPath(AFIRE_ASSETS_DIR);
            foxPath.AppendUtf8("/models/Fox.glb");
            humanAsset = w.Assets().LoadSkinnedGltf(foxPath.CStr());
        }
        if (humanAsset.mesh && humanAsset.skeleton) {
            useHumanAvatar = true;
            if (humanAsset.PrimaryBaseColor()) {
                w.Assets().RegisterTexture(humanAsset.PrimaryBaseColor(), "afire/maze3d/human_basecolor");
            }
            humanModelBindFix = humanAsset.bindUpAlignment.Normalized();
            humanModelYawOffset = humanAsset.bindFacingYawOffset + Afire::Pi;
            if (!loadedCesium) {
                humanModelYawOffset = Afire::HalfPi;
            }

            Afire::Vector3 bmin{};
            Afire::Vector3 bmax{};
            bool haveBounds = false;
            {
                const Afire::Array<Afire::SkinnedMesh::Vertex>& sv = humanAsset.mesh->GetVertices();
                if (!sv.IsEmpty()) {
                    haveBounds = true;
                    bmin = sv[0].position;
                    bmax = sv[0].position;
                    for (std::size_t vi = 1; vi < sv.GetSize(); ++vi) {
                        const Afire::Vector3& p = sv[vi].position;
                        bmin.x = std::min(bmin.x, p.x);
                        bmin.y = std::min(bmin.y, p.y);
                        bmin.z = std::min(bmin.z, p.z);
                        bmax.x = std::max(bmax.x, p.x);
                        bmax.y = std::max(bmax.y, p.y);
                        bmax.z = std::max(bmax.z, p.z);
                    }
                }
            }
            Afire::Vector3 rbmin = bmin;
            Afire::Vector3 rbmax = bmax;
            if (haveBounds) {
                RotateAabbByQuaternion(bmin, bmax, humanModelBindFix, rbmin, rbmax);
            }
            constexpr float kTargetHeightM = 1.75F;
            float sc = 0.04F;
            if (haveBounds) {
                const float h = std::max(1.0e-4F, rbmax.y - rbmin.y);
                sc = kTargetHeightM / h;
            }
            Afire::GameObject* vis = w.Entities().Create();
            vis->GetName() = Afire::Utf8String("Maze3DPlayerVisual");
            vis->SetParent(playerGo);
            Afire::TransformComponent* vtr = vis->AddComponent<Afire::TransformComponent>();
            vtr->SetUniformScale(sc);
            if (haveBounds) {
                vtr->SetTranslation({0.0F, -rbmin.y * sc, 0.0F});
            }
            vis->AddComponent<Afire::SkinnedMeshComponent>(humanAsset.mesh);
            playerCharAnimFsm = vis->AddComponent<Afire::Character3DAnimFsmComponent>();
            playerAnimator = vis->AddComponent<Afire::AnimatorComponent>(
                    humanAsset.skeleton, humanAsset.walkClipIndex, 1.0F);
            playerCharAnimFsm->ConfigureLocomotionFromSkeleton(*humanAsset.skeleton, humanAsset.walkClipIndex);
            playerCharAnimFsm->SetWalkSpeedThreshold(0.35F);
            playerCharAnimFsm->SetRunSpeedThreshold(2.5F);
            playerCharAnimFsm->SetLocomotionBlendEnabled(true);
            if (humanAsset.PrimaryBaseColor()) {
                if (Afire::MaterialComponent* fm = vis->AddComponent<Afire::MaterialComponent>(
                            humanAsset.PrimaryBaseColor(), Afire::Vector3::One)) {
                    fm->SetMetallic(0.0F);
                    fm->SetRoughness(0.55F);
                }
            } else {
                vis->AddComponent<Afire::MaterialComponent>();
            }
            characterAvatarHudName = loadedCesium ? Afire::Utf8String("CesiumMan")
                                                  : Afire::Utf8String("Fox (fallback)");
        } else {
            useHumanAvatar = false;
            characterAvatarHudName = Afire::Utf8String("Cube (glTF missing)");
            Afire::GameObject* vis = w.Entities().Create();
            vis->GetName() = Afire::Utf8String("Maze3DPlayerVisual");
            vis->SetParent(playerGo);
            Afire::TransformComponent* vtr = vis->AddComponent<Afire::TransformComponent>();
            vtr->SetTranslation({0.0F, 0.21F, 0.0F});
            vtr->SetUniformScale(0.42F);
            vis->AddComponent<Afire::MeshComponent>(
                    unitCubeAsset, Afire::SceneMeshSlot::UnitCube, Afire::Vector3{1.0F, 0.92F, 0.08F});
        }

        roots.PushBack(playerGo);

        {
            const float pathX = originX + (static_cast<float>(kMazeW / 2) + 0.5F) * kCellWorld;
            const float pathZ = originZ + (static_cast<float>(kMazeH / 2) + 0.5F) * kCellWorld;
            patrolPathGo = w.Entities().Create();
            patrolPathGo->GetName() = Afire::Utf8String("Maze3DPatrolPath");
            Afire::TransformComponent* pathTr = patrolPathGo->AddComponent<Afire::TransformComponent>();
            pathTr->SetTranslation({pathX, 0.0F, pathZ});
            Afire::PatrolPathComponent* patrol = patrolPathGo->AddComponent<Afire::PatrolPathComponent>();
            patrol->SetLooping(true);
            const float leg = kCellWorld * 2.0F;
            patrol->GetWaypoints().PushBack(Afire::Vector3::Zero);
            patrol->GetWaypoints().PushBack({leg, 0.0F, 0.0F});
            patrol->GetWaypoints().PushBack({leg, 0.0F, leg});
            patrol->GetWaypoints().PushBack({0.0F, 0.0F, leg});
            roots.PushBack(patrolPathGo);

            guardGo = w.Entities().Create();
            guardGo->GetName() = Afire::Utf8String("Maze3DGuard");
            Afire::TransformComponent* guardTr = guardGo->AddComponent<Afire::TransformComponent>();
            guardTr->SetTranslation({pathX, 0.85F, pathZ});
            guardTr->SetUniformScale(0.55F);
            guardGo->AddComponent<Afire::MeshComponent>(
                    unitCubeAsset, Afire::SceneMeshSlot::UnitCube, Afire::Vector3{0.92F, 0.22F, 0.18F});
            if (Afire::MaterialComponent* gm = guardGo->AddComponent<Afire::MaterialComponent>()) {
                gm->SetEmissive({0.95F, 0.28F, 0.12F}, 2.4F);
                gm->SetRoughness(0.4F);
            }
            Afire::NavMeshAgentComponent* nav = guardGo->AddComponent<Afire::NavMeshAgentComponent>();
            nav->SetPatrolPathObject(patrolPathGo);
            Afire::AiAgentComponent* agent = guardGo->AddComponent<Afire::AiAgentComponent>();
            agent->SetMaxSpeed(3.2F);
            agent->SetSteeringPlane(Afire::AiSteeringPlane::XzWorld);
            guardPerception = guardGo->AddComponent<Afire::PerceptionSensorComponent>();
            guardPerception->SetSightRadius(9.5F);
            guardPerception->SetSightFovDegrees(130.0F);
            guardPerception->SetHearingRadius(6.0F);
            roots.PushBack(guardGo);
        }

        Array<Maze3DCell> floorCells;
        for (int j = 0; j < kMazeH; ++j) {
            for (int i = 0; i < kMazeW; ++i) {
                if (cells[static_cast<std::size_t>(j * kMazeW + i)] != 0) {
                    continue;
                }
                if (i == spawnI && j == spawnJ) {
                    continue;
                }
                if ((i == 1 && j == 1) || (i == 1 && j == 2) || (i == 2 && j == 1)) {
                    continue;
                }
                floorCells.PushBack(Maze3DCell{i, j});
            }
        }
        ShuffleMazeCells3(floorCells, static_cast<unsigned>(kMazeW * 49999 + kMazeH * 131U + 29U));
        constexpr int kMaxGems = 28;
        gemsTotal = static_cast<int>(floorCells.GetSize());
        if (gemsTotal > kMaxGems) {
            gemsTotal = kMaxGems;
        }
        for (int gi = 0; gi < gemsTotal; ++gi) {
            const Maze3DCell c = floorCells[static_cast<std::size_t>(gi)];
            Afire::GameObject* gem = w.Entities().Create();
            gem->GetName() = Afire::Utf8String("Maze3DGem");
            Afire::TransformComponent* gtr = gem->AddComponent<Afire::TransformComponent>();
            const float gx = originX + (static_cast<float>(c.i) + 0.5F) * kCellWorld;
            const float gz = originZ + (static_cast<float>(c.j) + 0.5F) * kCellWorld;
            gtr->SetTranslation({gx, 0.28F, gz});
            gtr->SetUniformScale(0.22F);
            const float hue = static_cast<float>(gi) * 0.37F;
            const Afire::Vector3 rgb{
                    0.35F + 0.45F * std::fabs(std::sin(hue)),
                    0.55F + 0.35F * std::fabs(std::sin(hue + 2.1F)),
                    0.85F + 0.15F * std::fabs(std::sin(hue + 4.2F))};
            gem->AddComponent<Afire::MeshComponent>(
                    unitCubeAsset, Afire::SceneMeshSlot::UnitCube, rgb);
            if (Afire::MaterialComponent* gm = gem->AddComponent<Afire::MaterialComponent>()) {
                gm->SetEmissive({rgb.x * 1.4F, rgb.y * 1.35F, rgb.z * 1.3F}, 3.2F);
                gm->SetRoughness(0.35F);
            }
            if (Afire::ParticleEmitterComponent* pe = gem->AddComponent<Afire::ParticleEmitterComponent>()) {
                pe->SetMaxParticles(180);
                pe->SetEmissionRate(36.0F);
                pe->SetLifetime(0.4F, 1.05F);
                pe->SetStartEndSize(0.11F, 0.018F);
                const Afire::Vector4 c0{
                        std::min(1.0F, rgb.x * 1.25F),
                        std::min(1.0F, rgb.y * 1.22F),
                        std::min(1.0F, rgb.z * 1.18F),
                        1.0F};
                const Afire::Vector4 c1{rgb.x * 0.55F, rgb.y * 0.5F, rgb.z * 0.85F, 0.0F};
                pe->SetStartEndColor(c0, c1);
                pe->SetGravity({0.0F, 0.55F, 0.0F});
                pe->SetEmissionDirection({0.0F, 1.0F, 0.0F});
                pe->SetSpreadAngleRadians(1.25F);
                pe->SetSpeedRange(0.25F, 1.05F);
            }
            gemObjects.PushBack(gem);
            gemBasePositions.PushBack({gx, 0.28F, gz});
        }

        const float mazeCenterX = originX + 0.5F * static_cast<float>(kMazeW) * kCellWorld;
        const float mazeCenterZ = originZ + 0.5F * static_cast<float>(kMazeH) * kCellWorld;

        Afire::GameObject* lightA = w.Entities().Create();
        lightA->GetName() = Afire::Utf8String("Maze3DLightA");
        Afire::TransformComponent* lta = lightA->AddComponent<Afire::TransformComponent>();
        lta->SetTranslation({mazeCenterX - kCellWorld * 4.0F, 14.0F, mazeCenterZ - kCellWorld * 3.0F});
        lightA->AddComponent<Afire::PointLightComponent>(Afire::Vector3{0.38F, 0.72F, 1.0F}, 3.2F, kCellWorld * 9.0F)
                ->SetCastsShadow(false);
        roots.PushBack(lightA);

        Afire::GameObject* lightB = w.Entities().Create();
        lightB->GetName() = Afire::Utf8String("Maze3DLightB");
        Afire::TransformComponent* ltb = lightB->AddComponent<Afire::TransformComponent>();
        ltb->SetTranslation({mazeCenterX + kCellWorld * 5.0F, 10.0F, mazeCenterZ + kCellWorld * 4.0F});
        lightB->AddComponent<Afire::PointLightComponent>(Afire::Vector3{1.0F, 0.42F, 0.26F}, 2.6F, kCellWorld * 7.5F)
                ->SetCastsShadow(false);
        roots.PushBack(lightB);

        helpHud.Mount(w, "3D maze");
        helpHud.SetControlHints("FP WASD · guard patrols (NavMeshAgent+AiAgent) · F1 mouse");

        rig = {};
        rig.mode = Afire::CharacterCameraMode::FirstPerson;
        rig.groundY = 0.0F;
        rig.characterPosition = {px, 0.0F, pz};
        rig.moveSpeed = kCellWorld * (14.0F / 2.25F);
        rig.runSpeed = rig.moveSpeed * 1.65F;
        rig.mouseSensitivity = 0.12F;
        rig.firstPersonEyeHeight = 1.62F;
        rig.firstPersonForwardNudge = 0.22F;
        rig.cameraPitch = 0.0F;
        rig.cameraYaw = std::atan2(0.01F, -1.0F);
        rig.characterVisualYaw = rig.cameraYaw;
        rig.characterFacingYawOffset = humanModelYawOffset;
        rig.characterRootBindOrientation = humanModelBindFix;

        PhysicsWorld3DSettings& phys = physics.GetWorld3D().GetSettings();
        phys.gravityY = 0.0F;
        phys.maxFallSpeed = 500.0F;

        context.GetInput().SetCursorCaptured(true);

        if (audioEngine != nullptr) {
            audioEngine->ClearBackgroundMusic();
            audioEngine = nullptr;
        }
        audioEngine = context.TryGetSoundEngine();
        if (audioEngine != nullptr && audioEngine->IsRunning()) {
            if (Afire::SharedPtr<Afire::SoundClip> bgm =
                        TryLoadSoundClipFromBundledAsset("assets/audio/Medieval_2_6_loop.wav")) {
                audioEngine->SetBackgroundMusic(bgm, 0.28F, true);
            }
        }
    }

void Maze3DDemo::Unload(Afire::GameWorld& w)
{
        helpHud.Unmount(w);
        if (audioEngine != nullptr) {
            audioEngine->ClearBackgroundMusic();
            audioEngine = nullptr;
        }
        for (std::size_t i = 0; i < gemObjects.GetSize(); ++i) {
            if (gemObjects[i] != nullptr) {
                w.DestroyGameObject(gemObjects[i]);
            }
        }
        gemObjects.Clear();
        gemBasePositions.Clear();
        wallTorches.Clear();
        for (std::size_t i = 0; i < roots.GetSize(); ++i) {
            if (roots[i] != nullptr) {
                w.DestroyGameObject(roots[i]);
            }
        }
        roots.Clear();
        unitCubeAsset.Reset();
        groundAsset.Reset();
        wallBrickTex.Reset();
        skyBoxMesh.Reset();
        skyEquirectTex.Reset();
        mazeSkyObject = nullptr;
        mazeSkyTransform = nullptr;
        mazeSkyMeshComp = nullptr;
        mazeSkyComp = nullptr;
        mazeSkyMat = nullptr;
        playerGo = nullptr;
        playerTr = nullptr;
        playerRb = nullptr;
        playerAnimator = nullptr;
        playerCharAnimFsm = nullptr;
        patrolPathGo = nullptr;
        guardGo = nullptr;
        guardPerception = nullptr;
        useHumanAvatar = false;
        wallTorches.Clear();
        gemBasePositions.Clear();
        sceneTime = 0.0F;
    }

void Maze3DDemo::Simulate(const Afire::FrameTiming& timing, Afire::IEngineContext& context, Afire::GameWorld& world)
{
        sceneTime += timing.totalTimeSeconds;
        Afire::IInput& in = context.GetInput();
        const float dt = timing.deltaTimeSeconds;

        for (std::size_t ti = 0; ti < wallTorches.GetSize(); ++ti) {
            WallTorch& torch = wallTorches[ti];
            if (torch.light == nullptr) {
                continue;
            }
            const float flicker = 0.86F + 0.10F * std::sin(sceneTime * 7.8F + torch.phase)
                    + 0.06F * std::sin(sceneTime * 13.5F + torch.phase * 1.7F);
            torch.light->SetIntensity(torch.baseIntensity * flicker);
        }

        if (in.IsKeyPressedThisFrame(GLFW_KEY_F1)) {
            in.SetCursorCaptured(!in.IsCursorCaptured());
        }
        if (in.IsCursorCaptured() && timing.frameIndex > 0) {
            rig.AddLook(in.GetMouseDeltaX(), in.GetMouseDeltaY());
        }

        UpdateMazeSkyTransform();

        if (playerRb != nullptr && playerTr != nullptr) {
            const Afire::Vector3 pFeet = playerTr->GetLocalTransform().translation;
            rig.characterPosition.x = pFeet.x;
            rig.characterPosition.y = rig.groundY;
            rig.characterPosition.z = pFeet.z;

            const float sy = std::sin(rig.cameraYaw);
            const float cy = std::cos(rig.cameraYaw);
            Afire::Vector3 flatF{sy, 0.0F, -cy};
            Afire::Vector3 flatR = Afire::Vector3::Cross(flatF, Afire::Vector3::UnitY);
            if (flatR.LengthSquared() < Afire::Epsilon) {
                flatR = Afire::Vector3::UnitX;
            } else {
                flatR = flatR.Normalized();
            }

            Afire::Vector3 moveAccum{};
            if (in.IsKeyDown(GLFW_KEY_W) || in.IsKeyDown(GLFW_KEY_UP)) {
                moveAccum += flatF;
            }
            if (in.IsKeyDown(GLFW_KEY_S) || in.IsKeyDown(GLFW_KEY_DOWN)) {
                moveAccum -= flatF;
            }
            if (in.IsKeyDown(GLFW_KEY_D) || in.IsKeyDown(GLFW_KEY_RIGHT)) {
                moveAccum += flatR;
            }
            if (in.IsKeyDown(GLFW_KEY_A) || in.IsKeyDown(GLFW_KEY_LEFT)) {
                moveAccum -= flatR;
            }

            const float moveLen2 = moveAccum.LengthSquared();
            const bool moving = moveLen2 > Afire::Epsilon;
            const bool sprint = moving
                    && (in.IsKeyDown(GLFW_KEY_LEFT_SHIFT) || in.IsKeyDown(GLFW_KEY_RIGHT_SHIFT));
            if (moving) {
                const float speed = sprint ? rig.runSpeed : rig.moveSpeed;
                const Afire::Vector3 wish = moveAccum.Normalized() * speed;
                playerRb->SetVelocity({wish.x, 0.0F, wish.z});
                rig.characterVisualYaw = std::atan2(wish.x, -wish.z);
            } else {
                playerRb->SetVelocity(Afire::Vector3::Zero);
            }

            if (playerCharAnimFsm != nullptr) {
                float speedParam = 0.0F;
                if (moving) {
                    speedParam = sprint ? playerCharAnimFsm->GetRunSpeedThreshold()
                                        : playerCharAnimFsm->GetWalkSpeedThreshold();
                }
                playerCharAnimFsm->SetLocomotionAnalogSpeed(speedParam);
            }

            {
                const Afire::Quaternion qYaw = Afire::Quaternion::FromAxisAngle(
                        Afire::Vector3::UnitY, rig.characterVisualYaw + humanModelYawOffset);
                playerTr->SetRotation(
                        useHumanAvatar ? (qYaw * humanModelBindFix).Normalized() : qYaw.Normalized());
            }

            world.Physics(physics).Simulate3D(timing);
            world.Simulation().RunAi(timing, context);

            const Afire::Vector3 p = playerTr->GetLocalTransform().translation;
            rig.characterPosition.x = p.x;
            rig.characterPosition.y = rig.groundY;
            rig.characterPosition.z = p.z;

            constexpr float kCollectRadius = 0.72F * (kCellWorld / 2.25F);
            const float magnetRadius = kCollectRadius * 1.35F;
            const float cr2 = kCollectRadius * kCollectRadius;
            const float mr2 = magnetRadius * magnetRadius;
            for (std::size_t gi = 0; gi < gemObjects.GetSize();) {
                Afire::GameObject* gem = gemObjects[gi];
                if (gem == nullptr) {
                    gemObjects.RemoveAt(gi);
                    gemBasePositions.RemoveAt(gi);
                    continue;
                }
                Afire::TransformComponent* gtr = gem->GetComponent<Afire::TransformComponent>();
                if (gtr == nullptr) {
                    world.DestroyGameObject(gem);
                    gemObjects.RemoveAt(gi);
                    gemBasePositions.RemoveAt(gi);
                    continue;
                }
                const Afire::Vector3 base = gemBasePositions[gi];
                const float bob = std::sin(sceneTime * 3.8F + static_cast<float>(gi) * 0.61F) * 0.08F;
                const float spin = sceneTime * 1.6F + static_cast<float>(gi) * 0.42F;
                Afire::Vector3 gpos = base;
                gpos.y += bob;
                const float dx0 = gpos.x - p.x;
                const float dz0 = gpos.z - p.z;
                const float d2xz = dx0 * dx0 + dz0 * dz0;
                if (d2xz < mr2 && d2xz > 1.0e-4F) {
                    const float pull = std::min(1.0F, (mr2 - d2xz) / mr2) * 7.5F * dt;
                    gpos.x -= dx0 * pull;
                    gpos.z -= dz0 * pull;
                }
                gtr->SetTranslation(gpos);
                gtr->SetRotation(Afire::Quaternion::FromAxisAngle(Afire::Vector3::UnitY, spin));

                const float dx = gpos.x - p.x;
                const float dy = gpos.y - p.y;
                const float dz = gpos.z - p.z;
                if (dx * dx + dy * dy + dz * dz <= cr2) {
                    world.GetVfxSubsystem().Queue("loot_sparkle", gpos);
                    world.GetVfxSubsystem().Queue("impact", {gpos.x, gpos.y + 0.15F, gpos.z});
                    world.DestroyGameObject(gem);
                    gemObjects.RemoveAt(gi);
                    gemBasePositions.RemoveAt(gi);
                    ++gemsCollected;
                    DemoAudio::QueueCue(*playerGo, DemoSfx::ClipGemCollect(), 0.95F);
                    continue;
                }
                ++gi;
            }
        }

        {
            bool guardSeesPlayer = false;
            if (guardPerception != nullptr && playerGo != nullptr) {
                const Afire::Array<Afire::GameObject*>& detected = guardPerception->GetDetectedObjects();
                for (std::size_t di = 0; di < detected.GetSize(); ++di) {
                    if (detected[di] == playerGo) {
                        guardSeesPlayer = true;
                        break;
                    }
                }
            }
            const std::string hud = std::format(
                    "{}×{} — {} — {} walls — {} torches ({} lit) — gems {}/{} — guard {}",
                    kMazeW,
                    kMazeH,
                    characterAvatarHudName.CStr(),
                    wallCount,
                    wallTorches.GetSize() + static_cast<std::size_t>(emissiveTorchCount),
                    wallTorches.GetSize(),
                    gemsCollected,
                    gemsTotal,
                    guardSeesPlayer ? "ALERT" : "patrol");
            helpHud.SetDetail(hud.c_str());
        }
        helpHud.Update(timing, context);
        (void)dt;
    }

void Maze3DDemo::Render(Afire::Scene& scene, Afire::GameWorld& world, Afire::IEngineContext& context)
{
        int fbW = 0;
        int fbH = 0;
        context.GetFramebufferSize(fbW, fbH);
        UpdateMazeSkyTransform();

        const float aspect = (fbH > 0) ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0F;

        const Afire::Matrix4 proj =
                Afire::Matrix4::PerspectiveVulkan(Afire::DegreesToRadians(60.0F), aspect, 0.12F, 720.0F);
        const Afire::Matrix4 view = rig.ViewMatrix();
        const Afire::Matrix4 viewProj = proj * view;

        if (playerGo != nullptr) {
            SetSkinnedMeshesUnderRootActive(
                    *playerGo, rig.mode != Afire::CharacterCameraMode::FirstPerson);
        }

        const Afire::Vector3 pf = rig.ForwardWorld();
        Afire::Vector3 pr = Afire::Vector3::Cross(Afire::Vector3::UnitY, pf);
        if (pr.LengthSquared() < 1.0e-10F) {
            pr = Afire::Vector3::UnitX;
        } else {
            pr = pr.Normalized();
        }
        const Afire::Vector3 pu = Afire::Vector3::Cross(pf, pr).Normalized();

        Afire::LitSceneSubmitOptions opts{};
        opts.WithDirectionalLight(
                        Afire::Vector3{0.28F, 0.82F, 0.42F}.Normalized(),
                        {0.92F, 0.94F, 1.0F},
                        0.72F)
                .WithAmbient({0.11F, 0.10F, 0.13F})
                .WithParticles(true, pr, pu)
                .WithSceneTime(0.035F)
                .WithSceneForCulling(&scene);

        Afire::SceneRenderParams params{};
        world.Rendering().FillLit(context, viewProj, rig.CameraWorldPosition(), opts, params);
        params.lightingProfile = Afire::SceneLightingProfile::NightInterior;
        params.useTimeOfDay = true;
        params.timeOfDay = 0.035F;
        params.directionalShadowsEnabled = true;
        params.punctualShadowsEnabled = false;
        params.ssaoEnabled = false;
        Afire::PaintUiCanvases(world, params, fbW, fbH);
        helpHud.PatchSceneRenderParams(params, world);
        context.SetSceneRenderParams(params);
    }

void Maze3DDemo::ApplyMazeSkyVisuals()
{
        if (mazeSkyComp == nullptr || mazeSkyMeshComp == nullptr || mazeSkyMat == nullptr) {
            return;
        }
        mazeSkyComp->SetSkyMode(Afire::SceneSkyMode::Box);
        if (mazeSkyHasEquirect && skyEquirectTex) {
            mazeSkyComp->SetTint(Afire::Vector3::One);
            mazeSkyMeshComp->SetAlbedo(Afire::Vector3::One);
            mazeSkyMat->SetBaseColorTexture(skyEquirectTex);
        } else {
            mazeSkyComp->SetTint({0.22F, 0.34F, 0.58F});
            mazeSkyMeshComp->SetAlbedo(mazeSkyComp->GetTint());
            mazeSkyMat->SetBaseColorTexture(Afire::SharedPtr<Afire::Texture2D>{});
        }
    }

void Maze3DDemo::UpdateMazeSkyTransform()
{
        if (mazeSkyTransform == nullptr) {
            return;
        }
        mazeSkyTransform->SetTranslation(rig.CameraWorldPosition());
        mazeSkyTransform->SetRotation(Afire::Quaternion::Identity);
        mazeSkyTransform->SetUniformScale(98.0F);
    }
}  // namespace Afire
