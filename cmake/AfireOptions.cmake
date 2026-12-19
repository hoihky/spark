# Afire build toggles (included from root CMakeLists.txt).

option(AFIRE_BUILD_TESTS "Build Afire unit tests (GoogleTest)" OFF)
option(AFIRE_BUILD_ENGINE_SHARED "Build AfireEngine as a shared library (OFF = static)" OFF)
option(AFIRE_BUILD_ENGINE_DEMOS "Compile shell/demo sources into AfireEngine (OFF for slim editor/game DLL)" ON)
option(AFIRE_BUILD_EDITOR "Compile afire/editor authoring module into AfireEngine" OFF)
option(AFIRE_BUILD_AFIRE_EDITOR "Build AfireEditor standalone executable (requires AFIRE_BUILD_EDITOR)" OFF)
option(AFIRE_BUILD_DEMO "Build AfireDemo sample executable (shell + demos)" ON)
option(AFIRE_BUILD_GAMEPLAY "Build AfireGameplay kit (combat, pickups, game flow)" ON)
