# CMake configuration for Spark unit tests (Phase 0 physics foundation).
set(_SPARK_CMAKE_MODULE_DIR "${CMAKE_CURRENT_LIST_DIR}")

function(spark_add_physics_tests)
    include("${_SPARK_CMAKE_MODULE_DIR}/SparkFetchContent.cmake")
    spark_fetchcontent_before_populate()
    include(FetchContent)

    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

    FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.15.2
    )
    FetchContent_MakeAvailable(googletest)

    add_executable(SparkPhysicsTests
            tests/physics/Collision2DMathTest.cpp
            tests/physics/Collision3DMathTest.cpp
            tests/physics/ShapeNarrowPhaseTest.cpp
            tests/physics/ColliderSnapshotTest.cpp
            tests/physics/ColliderBakePipelineTest.cpp
            tests/physics/DynamicColliderTest.cpp
            tests/physics/PhysicsWorld2DIntegrationTest.cpp
            tests/physics/Gameplay2DComponentsTest.cpp
            tests/physics/GameplayFlowComponentsTest.cpp
            tests/physics/GridNav2DComponentsTest.cpp
            tests/physics/Combat2DComponentsTest.cpp
            tests/physics/Combat3DComponentsTest.cpp
            tests/physics/MotionArbitratorTest.cpp
            tests/physics/PhysicsCollider3DFilterTest.cpp
            tests/physics/PhysicsWorld3DIntegrationTest.cpp
            tests/physics/SimulationContractTest.cpp
            tests/physics/PhysicsWorld3DTier2Test.cpp
            tests/forge/ForgeLangTest.cpp
            tests/animation/AnimationJointMaskTest.cpp
            tests/animation/CombatGraphRunnerTest.cpp
            tests/animation/CardinalDirectionMixerTest.cpp
            tests/physics/Level2DComponentsTest.cpp
            tests/scene/MaterialLibraryRoundTripTest.cpp
            tests/scene/GltfDisplayCompatibilityTest.cpp
            tests/scene/GltfSceneGraphTest.cpp
            tests/scene/GltfDracoTest.cpp
            tests/scene/GltfMeshoptTest.cpp
            tests/scene/GltfSkinnedCompressionTest.cpp
            tests/scene/GltfSkinnedLoadValidationTest.cpp
            tests/scene/GltfSkinnedMultiPrimitiveTest.cpp
            tests/scene/BrainStemLitSubmitEndToEndTest.cpp
            tests/scene/SampleAssetCatalogTest.cpp
            tests/scene/GltfVisualParityTest.cpp
            tests/scene/GameplayComponentRoundTripTest.cpp
            tests/scene/SceneDocumentRoundTripTest.cpp
            tests/scene/GameWorldDestroyQueueTest.cpp
            tests/scene/GameObjectEcsApiTest.cpp
            tests/scene/GameWorldEcsApiP1Test.cpp
            tests/scene/AssetLifetimeApiTest.cpp
            tests/scene/StabilityApiTest.cpp
            tests/scene/ApiConsistencyTest.cpp
            tests/scene/RegionAssetStreamerTest.cpp
            tests/scene/PlatformerLevelSceneRoundTripTest.cpp
            tests/scene/TilemapGameplayPlacementTest.cpp
            tests/scene/TileGameplayPropertiesTest.cpp
            tests/gameplay/GameplayDataTableTest.cpp
            tests/gameplay/GameplayKitTest.cpp
            tests/ai/SteeringPathFollowing2DTest.cpp
            tests/save/GameSaveTest.cpp
            tests/scene/SceneEditorSmokeTest.cpp
            tests/scene/LevelPortalNameTest.cpp
            tests/scene/ParticleEmitterBurstTest.cpp
            tests/scene/VfxAssetP2Test.cpp
            tests/scene/VfxCompositeP3Test.cpp
            tests/scene/VfxParticleModuleP4Test.cpp
            tests/scene/VfxIntegrationP5Test.cpp
            tests/animation/AnimBlend1DTest.cpp
            tests/animation/RootMotionSamplerTest.cpp
            tests/animation/SkeletonPaletteBlendTest.cpp
            tests/animation/SkeletonPaletteCacheTest.cpp
            tests/scene/SkinnedAnimationBudgetTest.cpp
            tests/scene/SkinnedGltfPbrTest.cpp
            tests/animation/SkinnedIkTest.cpp
            tests/scene/GltfAnimationEventsTest.cpp
            tests/scene/WaterSurfaceMeshTest.cpp
            tests/scene/SceneWaterSubmitTest.cpp
            tests/scene/SceneShadowFlagsTest.cpp
            tests/scene/EngineApiFacadeTest.cpp
            tests/scene/OptionalTest.cpp
            tests/scene/GerstnerWaveSurfaceTest.cpp
            tests/scene/WaterPresetAssetLoaderTest.cpp
            tests/scene/TilemapCapturePickTest.cpp
            tests/scene/TilemapEditSessionTest.cpp
            tests/scene/TilemapDerivedDataRebakeTest.cpp
            tests/scene/TilemapEditValidatorTest.cpp
            tests/audio/ProceduralSoundTest.cpp
            tests/scene/TerrainHeightSampleTest.cpp
            tests/scene/GrassFieldScatterTest.cpp
            tests/scene/GrassFieldInstanceDistanceSortTest.cpp
            tests/scene/GrassChunkFrustumCullTest.cpp
            tests/scene/RenderTextureTest.cpp
            tests/scene/WaterScreenSpaceReflectionTest.cpp
            tests/scene/WaterWaveDirectionTest.cpp
            tests/scene/SceneSpatialIndexTest.cpp
            tests/scene/SceneDrawListSorterTest.cpp
            tests/scene/LitSceneFrustumCullTest.cpp
            tests/scene/ComponentSnapshotRegistryBuiltInHandlersTest.cpp
            tests/scene/FpsCampaignSceneComponentsTest.cpp
            tests/scene/FpsGameplaySnapshotRoundTripTest.cpp
            tests/scene/LitSceneWaterFillTest.cpp
            tests/scene/SkinnedAnimationBudgetCountersTest.cpp
            tests/scene/FullFrameIntegrationGoldenTest.cpp
            tests/scene/Scene2DSubmitCapsTest.cpp
            tests/scene/LitSceneSubmit2DLightingTest.cpp
            tests/scene/LitSceneSubmitShadowPriorityTest.cpp
            tests/scene/CustomGroundPlaneSubmitTest.cpp
            tests/scene/DrawableSortSceneDrawTest.cpp
            tests/scene/TransparentPassPartitionTest.cpp
            tests/render/PunctualShadowSelectionTest.cpp
            tests/scene/MeshInstancedSubmitTest.cpp
            tests/scene/MeshInstancedShadowCastTest.cpp
            tests/scene/MeshInstancedLodBucketTest.cpp
            tests/scene/MeshLodSelectorTest.cpp
            tests/scene/MeshLodSubmitTest.cpp
            tests/render/SceneModelPushConstantsSpirvLayoutTest.cpp
            tests/render/SceneShadowPushConstantsSpirvLayoutTest.cpp
            tests/render/SceneTextureLayerBudgetTest.cpp
            tests/scene/SkinnedDualMeshCpuPackTest.cpp
            tests/scene/SceneTextureLayerOverflowTest.cpp
    )

    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/SparkSpirvReflect.cmake)
    spark_attach_spirv_reflect(SparkPhysicsTests)
    add_dependencies(SparkPhysicsTests SparkShaders)

    target_link_libraries(SparkPhysicsTests PRIVATE SparkEngine GTest::gtest_main)

    target_include_directories(SparkPhysicsTests PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}
            ${CMAKE_CURRENT_SOURCE_DIR}/include
            ${CMAKE_CURRENT_BINARY_DIR}/include
    )

    if (NOT MSVC)
        target_compile_options(SparkPhysicsTests PRIVATE
                -Wall -Wextra -Wpedantic
                -Wno-missing-field-initializers
        )
    endif ()

    include(GoogleTest)
    # PRE_TEST: do not execute SparkPhysicsTests during CMake configure (saves ~60–90s on IDE reload).
    gtest_discover_tests(SparkPhysicsTests
            DISCOVERY_MODE PRE_TEST
            DISCOVERY_TIMEOUT 120
    )

    add_test(
            NAME RenderHardening_Tier0
            COMMAND SparkPhysicsTests
            --gtest_filter=SceneModelPushConstantsLayoutTest.*:SceneShadowPushConstantsLayoutTest.*:SceneTextureLayerBudgetTest.*:SkinnedDualMeshCpuPackTest.*
    )
    set_tests_properties(RenderHardening_Tier0 PROPERTIES LABELS "render_hardening")
endfunction()
