# AfireDemo, AfireEditor, tests, and warning flags (after AfireEngine exists).

if (AFIRE_BUILD_ENGINE_DEMOS)
    target_compile_definitions(AfireEngine PUBLIC AFIRE_HAS_ENGINE_DEMOS=1)
else ()
    target_compile_definitions(AfireEngine PUBLIC AFIRE_HAS_ENGINE_DEMOS=0)
endif ()

if (AFIRE_BUILD_GAMEPLAY)
    target_compile_definitions(AfireEngine PUBLIC AFIRE_HAS_GAMEPLAY=1)
else ()
    target_compile_definitions(AfireEngine PUBLIC AFIRE_HAS_GAMEPLAY=0)
endif ()

if (AFIRE_BUILD_GAMEPLAY)
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/AfireGameplay.cmake)
    afire_add_gameplay_library(AfireEngine)
    # Engine ECS sources (e.g. Projectile2D) call into AfireGameplay.
    if (AFIRE_BUILD_ENGINE_SHARED)
        target_link_libraries(AfireEngine PRIVATE AfireGameplay)
    else ()
        target_link_libraries(AfireEngine PUBLIC AfireGameplay)
    endif ()
endif ()

if (AFIRE_BUILD_DEMO)
    add_executable(AfireDemo src/main.cpp)
    target_link_libraries(AfireDemo PRIVATE AfireEngine)
endif ()

if (AFIRE_BUILD_AFIRE_EDITOR)
    add_subdirectory(afire_editor)
endif ()

if (AFIRE_BUILD_TESTS)
    include(CTest)
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/AfireTests.cmake)
    afire_add_physics_tests()
endif ()

set(AFIRE_WARNING_TARGETS AfireEngine)
if (AFIRE_BUILD_DEMO)
    list(APPEND AFIRE_WARNING_TARGETS AfireDemo)
endif ()
if (AFIRE_BUILD_AFIRE_EDITOR)
    list(APPEND AFIRE_WARNING_TARGETS AfireEditor)
endif ()
if (AFIRE_BUILD_GAMEPLAY)
    list(APPEND AFIRE_WARNING_TARGETS AfireGameplay)
endif ()
if (MSVC)
    foreach (_t IN LISTS AFIRE_WARNING_TARGETS)
        target_compile_options(${_t} PRIVATE /W4 /permissive-)
    endforeach ()
else ()
    foreach (_t IN LISTS AFIRE_WARNING_TARGETS)
        target_compile_options(${_t} PRIVATE
                -Wall -Wextra -Wpedantic
                -Wno-missing-field-initializers
        )
    endforeach ()
endif ()
