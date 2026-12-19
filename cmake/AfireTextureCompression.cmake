option(AFIRE_TEXTURE_COMPRESSION "Build BC7/ASTC encoders (used for KTX2 and optional runtime scene arrays)" ON)
option(AFIRE_ENABLE_ASTC_ENCODER
        "Download and build astc-encoder (runtime ASTC encode; BC7/RGBA8 work without it)" OFF)
option(AFIRE_SCENE_RUNTIME_BLOCK_COMPRESSION
        "Use BC7/ASTC scene texture arrays at runtime (slow upload; prefer pre-baked KTX2)" OFF)

function(afire_setup_texture_compression target_name)
    if (NOT AFIRE_TEXTURE_COMPRESSION)
        target_compile_definitions(${target_name} PRIVATE
                AFIRE_TEXTURE_COMPRESSION=0
                AFIRE_HAS_BC7ENC=0
                AFIRE_HAS_ASTCENC=0
                AFIRE_SCENE_RUNTIME_BLOCK_COMPRESSION=0)
        return()
    endif ()

    set(AFIRE_BC7ENC_DIR "${CMAKE_BINARY_DIR}/_deps/afire_bc7enc")
    set(AFIRE_BC7ENC_C "${AFIRE_BC7ENC_DIR}/bc7enc.c")
    set(AFIRE_BC7ENC_H "${AFIRE_BC7ENC_DIR}/bc7enc.h")
    if (NOT EXISTS "${AFIRE_BC7ENC_C}")
        file(MAKE_DIRECTORY "${AFIRE_BC7ENC_DIR}")
        message(STATUS "Downloading bc7enc.c")
        file(DOWNLOAD
                "https://raw.githubusercontent.com/richgel999/bc7enc/master/bc7enc.c"
                "${AFIRE_BC7ENC_C}"
                TLS_VERIFY ON)
    endif ()
    if (NOT EXISTS "${AFIRE_BC7ENC_H}")
        file(MAKE_DIRECTORY "${AFIRE_BC7ENC_DIR}")
        message(STATUS "Downloading bc7enc.h")
        file(DOWNLOAD
                "https://raw.githubusercontent.com/richgel999/bc7enc/master/bc7enc.h"
                "${AFIRE_BC7ENC_H}"
                TLS_VERIFY ON)
    endif ()

    if (NOT TARGET afire_bc7enc)
        add_library(afire_bc7enc STATIC "${AFIRE_BC7ENC_C}")
        target_include_directories(afire_bc7enc PUBLIC "${AFIRE_BC7ENC_DIR}")
        if (MSVC)
            target_compile_options(afire_bc7enc PRIVATE /W0)
        else ()
            target_compile_options(afire_bc7enc PRIVATE -w)
        endif ()
    endif ()

    set(AFIRE_ASTC_TGZ "${CMAKE_BINARY_DIR}/_deps/astc-encoder-5.0.1.tar.gz")
    set(AFIRE_ASTC_SRC "${CMAKE_BINARY_DIR}/_deps/astc-encoder-5.0.1")
    set(AFIRE_HAS_ASTCENC OFF)
    if (AFIRE_ENABLE_ASTC_ENCODER)
        if (EXISTS "${AFIRE_ASTC_TGZ}")
            file(SIZE "${AFIRE_ASTC_TGZ}" _afire_astc_tgz_size)
            if (_afire_astc_tgz_size LESS 1000)
                file(REMOVE "${AFIRE_ASTC_TGZ}")
            endif ()
        endif ()
        if (NOT EXISTS "${AFIRE_ASTC_SRC}/CMakeLists.txt")
            if (NOT EXISTS "${AFIRE_ASTC_TGZ}")
                message(STATUS "Downloading astc-encoder 5.0.1")
                file(DOWNLOAD
                        "https://github.com/ARM-software/astc-encoder/archive/refs/tags/5.0.1.tar.gz"
                        "${AFIRE_ASTC_TGZ}"
                        TLS_VERIFY ON
                        STATUS _afire_astc_dl_status)
                list(GET _afire_astc_dl_status 0 _afire_astc_dl_rc)
                if (NOT _afire_astc_dl_rc EQUAL 0)
                    file(REMOVE "${AFIRE_ASTC_TGZ}")
                endif ()
            endif ()
            if (EXISTS "${AFIRE_ASTC_TGZ}")
                message(STATUS "Extracting astc-encoder")
                execute_process(
                        COMMAND ${CMAKE_COMMAND} -E tar xzf "${AFIRE_ASTC_TGZ}"
                        WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/_deps"
                        RESULT_VARIABLE _afire_astc_extract_rc)
                if (_afire_astc_extract_rc EQUAL 0 AND EXISTS "${AFIRE_ASTC_SRC}/CMakeLists.txt")
                    set(AFIRE_HAS_ASTCENC ON)
                endif ()
            endif ()
        else ()
            set(AFIRE_HAS_ASTCENC ON)
        endif ()
    else ()
        message(STATUS "Afire: astc-encoder skipped (AFIRE_ENABLE_ASTC_ENCODER=OFF). BC7 / RGBA8 mips remain.")
    endif ()
    if (AFIRE_ENABLE_ASTC_ENCODER AND NOT AFIRE_HAS_ASTCENC)
        message(STATUS "Afire: astc-encoder unavailable; runtime ASTC encode disabled (BC7 / RGBA8 mips remain).")
    endif ()

    if (AFIRE_HAS_ASTCENC)
        set(ASTCENC_ISA_NATIVE ON CACHE BOOL "" FORCE)
        set(ASTCENC_CLI OFF CACHE BOOL "" FORCE)
        set(ASTCENC_UNITTEST OFF CACHE BOOL "" FORCE)
        set(ASTCENC_DECOMPRESSOR OFF CACHE BOOL "" FORCE)
        add_subdirectory("${AFIRE_ASTC_SRC}" "${CMAKE_BINARY_DIR}/_deps/afire_astc_encoder-build")
    endif ()

    target_compile_definitions(${target_name} PRIVATE AFIRE_TEXTURE_COMPRESSION=1 AFIRE_HAS_BC7ENC=1)
    if (AFIRE_SCENE_RUNTIME_BLOCK_COMPRESSION)
        target_compile_definitions(${target_name} PRIVATE AFIRE_SCENE_RUNTIME_BLOCK_COMPRESSION=1)
        message(STATUS "Afire: runtime BC7/ASTC scene texture arrays enabled (upload may stall).")
    else ()
        target_compile_definitions(${target_name} PRIVATE AFIRE_SCENE_RUNTIME_BLOCK_COMPRESSION=0)
    endif ()
    target_include_directories(${target_name} PRIVATE "${AFIRE_BC7ENC_DIR}")
    target_link_libraries(${target_name} PRIVATE afire_bc7enc)

    if (AFIRE_HAS_ASTCENC)
        target_compile_definitions(${target_name} PRIVATE AFIRE_HAS_ASTCENC=1)
        target_include_directories(${target_name} PRIVATE "${AFIRE_ASTC_SRC}/Source")
        target_link_libraries(${target_name} PRIVATE astcenc-native-static)
    else ()
        target_compile_definitions(${target_name} PRIVATE AFIRE_HAS_ASTCENC=0)
    endif ()
endfunction()
