# Optional Draco decoder for KHR_draco_mesh_compression (glTF Phase 3).

function(afire_setup_gltf_draco target)
    option(AFIRE_ENABLE_GLTF_DRACO "Decode KHR_draco_mesh_compression in glTF meshes" ON)
    if (NOT AFIRE_ENABLE_GLTF_DRACO)
        target_compile_definitions(${target} PUBLIC AFIRE_ENABLE_GLTF_DRACO=0)
        return()
    endif ()

    set(AFIRE_DRACO_VERSION "1.5.7")
    set(AFIRE_DRACO_TGZ "${CMAKE_BINARY_DIR}/_deps/draco-${AFIRE_DRACO_VERSION}.tar.gz")
    set(AFIRE_DRACO_SRC "${CMAKE_BINARY_DIR}/_deps/draco-${AFIRE_DRACO_VERSION}")

    # Remove stale FetchContent git checkout (empty .git-only dirs hang configure).
    if (EXISTS "${CMAKE_BINARY_DIR}/_deps/draco-src")
        if (NOT EXISTS "${CMAKE_BINARY_DIR}/_deps/draco-src/CMakeLists.txt")
            message(STATUS "Removing incomplete draco FetchContent checkout")
            file(REMOVE_RECURSE "${CMAKE_BINARY_DIR}/_deps/draco-src")
        endif ()
    endif ()

    if (EXISTS "${AFIRE_DRACO_TGZ}")
        file(SIZE "${AFIRE_DRACO_TGZ}" _afire_draco_tgz_size)
        if (_afire_draco_tgz_size LESS 1000)
            file(REMOVE "${AFIRE_DRACO_TGZ}")
        endif ()
    endif ()

    # Treat partial extracts (e.g. missing src/ after a tree rename) as absent.
    set(_afire_draco_version_h "${AFIRE_DRACO_SRC}/src/draco/core/draco_version.h")
    if (EXISTS "${AFIRE_DRACO_SRC}/CMakeLists.txt" AND NOT EXISTS "${_afire_draco_version_h}")
        message(STATUS "Removing incomplete draco source tree (missing draco_version.h)")
        file(REMOVE_RECURSE "${AFIRE_DRACO_SRC}")
        file(REMOVE_RECURSE "${CMAKE_BINARY_DIR}/_deps/afire_draco-build")
    endif ()

    if (NOT EXISTS "${AFIRE_DRACO_SRC}/CMakeLists.txt" OR NOT EXISTS "${_afire_draco_version_h}")
        if (NOT EXISTS "${AFIRE_DRACO_TGZ}")
            message(STATUS "Downloading draco ${AFIRE_DRACO_VERSION}")
            file(DOWNLOAD
                    "https://github.com/google/draco/archive/refs/tags/${AFIRE_DRACO_VERSION}.tar.gz"
                    "${AFIRE_DRACO_TGZ}"
                    TLS_VERIFY ON
                    STATUS _afire_draco_dl_status)
            list(GET _afire_draco_dl_status 0 _afire_draco_dl_rc)
            if (NOT _afire_draco_dl_rc EQUAL 0)
                file(REMOVE "${AFIRE_DRACO_TGZ}")
            endif ()
        endif ()
        if (EXISTS "${AFIRE_DRACO_TGZ}")
            message(STATUS "Extracting draco ${AFIRE_DRACO_VERSION}")
            file(REMOVE_RECURSE "${AFIRE_DRACO_SRC}")
            execute_process(
                    COMMAND ${CMAKE_COMMAND} -E tar xzf "${AFIRE_DRACO_TGZ}"
                    WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/_deps"
                    RESULT_VARIABLE _afire_draco_extract_rc)
            if (NOT _afire_draco_extract_rc EQUAL 0)
                file(REMOVE_RECURSE "${AFIRE_DRACO_SRC}")
            endif ()
        endif ()
    endif ()

    if (NOT EXISTS "${AFIRE_DRACO_SRC}/CMakeLists.txt" OR NOT EXISTS "${_afire_draco_version_h}")
        message(STATUS "Afire: draco unavailable; KHR_draco_mesh_compression disabled.")
        target_compile_definitions(${target} PUBLIC AFIRE_ENABLE_GLTF_DRACO=0)
        return()
    endif ()

    set(DRACO_TESTS OFF CACHE BOOL "" FORCE)
    set(DRACO_INSTALL OFF CACHE BOOL "" FORCE)
    set(DRACO_UNITY_PLUGIN OFF CACHE BOOL "" FORCE)
    set(DRACO_MAYA_PLUGIN OFF CACHE BOOL "" FORCE)
    set(DRACO_TRANSCODER OFF CACHE BOOL "" FORCE)
    set(DRACO_JS_GLUE OFF CACHE BOOL "" FORCE)
    set(DRACO_WASM OFF CACHE BOOL "" FORCE)

    set(_afire_draco_saved_cxx_flags "${CMAKE_CXX_FLAGS}")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -w")
    add_subdirectory("${AFIRE_DRACO_SRC}" "${CMAKE_BINARY_DIR}/_deps/afire_draco-build")
    set(CMAKE_CXX_FLAGS "${_afire_draco_saved_cxx_flags}")

    get_cmake_property(_afire_draco_targets BUILDSYSTEM_TARGETS)
    foreach (_afire_draco_target IN LISTS _afire_draco_targets)
        if (_afire_draco_target MATCHES "^draco")
            if (TARGET ${_afire_draco_target})
                target_compile_options(${_afire_draco_target} PRIVATE -w)
            endif ()
        endif ()
    endforeach ()

    set(DRACO_PLY_READER "${AFIRE_DRACO_SRC}/src/draco/io/ply_reader.cc")
    if (EXISTS "${DRACO_PLY_READER}")
        file(READ "${DRACO_PLY_READER}" DRACO_PLY_READER_CONTENT)
        if (NOT DRACO_PLY_READER_CONTENT MATCHES "#include <algorithm>")
            set(DRACO_PLY_READER_CONTENT "#include <algorithm>\n${DRACO_PLY_READER_CONTENT}")
            file(WRITE "${DRACO_PLY_READER}" "${DRACO_PLY_READER_CONTENT}")
        endif ()
    endif ()

    if (TARGET draco::draco)
        target_link_libraries(${target} PUBLIC draco::draco)
    else ()
        target_link_libraries(${target} PUBLIC draco_static)
    endif ()
    target_include_directories(${target} SYSTEM PUBLIC
            ${AFIRE_DRACO_SRC}/src
            ${CMAKE_BINARY_DIR})
    if (TARGET draco_static)
        add_dependencies(${target} draco_static)
    endif ()

    target_compile_definitions(${target} PUBLIC AFIRE_ENABLE_GLTF_DRACO=1)
endfunction()
