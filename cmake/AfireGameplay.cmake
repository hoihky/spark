# Optional gameplay kit (combat, pickups, game flow, fog-of-war). Not part of core AfireEngine.

set(AFIRE_GAMEPLAY_SOURCES
        src/afire/ecs/components/gameplay/HealthComponent.cpp
        src/afire/ecs/components/gameplay/DamageableComponent.cpp
        src/afire/ecs/components/gameplay/InteractableComponent.cpp
        src/afire/ecs/components/gameplay/PickupComponent.cpp
        src/afire/ecs/components/gameplay/GameStateComponent.cpp
        src/afire/ecs/components/gameplay/GameFlowTriggerComponent.cpp
        src/afire/ecs/components/gameplay/CombatHurtFlash3DComponent.cpp
        src/afire/ecs/components/gameplay/GameplayTeamComponent.cpp
        src/afire/ecs/components/gameplay/GameplayInventoryCollectorComponent.cpp
        src/afire/ecs/components/gameplay/DamageZone2DComponent.cpp
        src/afire/ecs/components/gameplay/FogOfWar2DComponent.cpp
        src/afire/gameplay/fog/FogOfWarExplorationMap.cpp
        src/afire/gameplay/fog/FogOfWarMaskTextureBuilder.cpp
        src/afire/gameplay/fog/FogOfWarScreenPresenter.cpp
        src/afire/gameplay/GameplayDataTable.cpp
        src/afire/gameplay/gameflow/GameFlowCoordinator.cpp
        src/afire/gameplay/gameflow/GameFlowPersistentData.cpp
        src/afire/gameplay/Combat2D.cpp
        src/afire/gameplay/Combat3D.cpp
        src/afire/gameplay/FloatingCombatTextPresenter.cpp
        src/afire/gameplay/GameplayDamageEvent.cpp
        src/afire/gameplay/GameplayDamageApplier.cpp
        src/afire/gameplay/GameplayDamageDeal.cpp
        src/afire/gameplay/GameplayInteractionQuery.cpp
        src/afire/gameplay/GameplayInteractionProcessor.cpp
        src/afire/gameplay/GameplayPickupDelivery.cpp
        src/afire/gameplay/GameplayTeamAffiliation.cpp
        src/afire/gameplay/GameplayTeamPolicy.cpp
        src/afire/gameplay/CameraBounds2DResolve.cpp
        src/afire/gameplay/GameplaySubsystem.cpp
        src/afire/gameplay/WorldGameplay.cpp
        src/afire/gameplay/AfireGameplayModule.cpp
        src/afire/ecs/components/animation/AnimationHitbox2DComponent.cpp
        src/afire/ecs/components/animation/AnimationMeleeHitComponent.cpp
)

function(afire_add_gameplay_library target_engine)
    if(TARGET AfireGameplay)
        return()
    endif()
    add_library(AfireGameplay STATIC ${AFIRE_GAMEPLAY_SOURCES})
    target_compile_definitions(AfireGameplay PUBLIC AFIRE_HAS_GAMEPLAY=1)
    # Afire may be add_subdirectory'd (CMAKE_SOURCE_DIR = parent game); use engine + repo includes.
    get_target_property(_afire_engine_includes ${target_engine} INTERFACE_INCLUDE_DIRECTORIES)
    if(_afire_engine_includes AND NOT _afire_engine_includes STREQUAL "_afire_engine_includes-NOTFOUND")
        target_include_directories(AfireGameplay PUBLIC ${_afire_engine_includes})
    endif()
    target_include_directories(AfireGameplay PUBLIC "${CMAKE_CURRENT_LIST_DIR}/../include")
    # Include paths only; AfireEngine links this kit (see AfireExecutables.cmake).
    set_target_properties(AfireGameplay PROPERTIES POSITION_INDEPENDENT_CODE ON)
endfunction()
