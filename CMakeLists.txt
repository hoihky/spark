cmake_minimum_required(VERSION 3.28)
project(Afire LANGUAGES CXX C)

# AppleClang (Xcode) and many CMake versions do not enable C++26 yet; use 23 until they catch up.
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- Dependencies ---
include(FetchContent)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/AfireFetchContent.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/AfirePathPrivacy.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/AfireRuntimeAssets.cmake)
afire_fetchcontent_before_populate()
FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.4
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

# Manifold mesh booleans for AfireForge carve/keep (CSG).
set(MANIFOLD_TEST OFF CACHE BOOL "" FORCE)
set(MANIFOLD_CROSS_SECTION OFF CACHE BOOL "" FORCE)
set(MANIFOLD_PAR OFF CACHE BOOL "" FORCE)
set(MANIFOLD_EXPORT OFF CACHE BOOL "" FORCE)
set(MANIFOLD_PYBIND OFF CACHE BOOL "" FORCE)
set(MANIFOLD_CBIND OFF CACHE BOOL "" FORCE)
set(MANIFOLD_JSBIND OFF CACHE BOOL "" FORCE)
set(MANIFOLD_FUZZ OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
        manifold
        GIT_REPOSITORY https://github.com/elalish/manifold.git
        GIT_TAG v3.0.1
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(manifold)

# Single-header stb_image (no git clone; avoids bad SHAs / shallow-fetch issues).
set(AFIRE_STB_DIR "${CMAKE_BINARY_DIR}/_deps/afire_stb")
set(AFIRE_STB_IMAGE_H "${AFIRE_STB_DIR}/stb_image.h")
if (NOT EXISTS "${AFIRE_STB_IMAGE_H}")
    file(MAKE_DIRECTORY "${AFIRE_STB_DIR}")
    message(STATUS "Downloading stb_image.h")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/nothings/stb/master/stb_image.h"
            "${AFIRE_STB_IMAGE_H}"
            TLS_VERIFY ON
    )
endif ()

set(AFIRE_STB_IMAGE_WRITE_H "${AFIRE_STB_DIR}/stb_image_write.h")
if (NOT EXISTS "${AFIRE_STB_IMAGE_WRITE_H}")
    file(MAKE_DIRECTORY "${AFIRE_STB_DIR}")
    message(STATUS "Downloading stb_image_write.h")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/nothings/stb/master/stb_image_write.h"
            "${AFIRE_STB_IMAGE_WRITE_H}"
            TLS_VERIFY ON
    )
endif ()

set(AFIRE_STB_TRUETYPE_H "${AFIRE_STB_DIR}/stb_truetype.h")
if (NOT EXISTS "${AFIRE_STB_TRUETYPE_H}")
    message(STATUS "Downloading stb_truetype.h")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/nothings/stb/master/stb_truetype.h"
            "${AFIRE_STB_TRUETYPE_H}"
            TLS_VERIFY ON
    )
endif ()

# Single-file decoders for Ogg Vorbis + MP3 (Afire::TryLoadSoundClipFromFile).
set(AFIRE_AUDIO_CODEC_DIR "${CMAKE_BINARY_DIR}/_deps/afire_audio_codecs")
# Upstream ships Vorbis as a single .c header-library (the old .h URL 404s).
set(AFIRE_STB_VORBIS_C "${AFIRE_AUDIO_CODEC_DIR}/stb_vorbis.c")
if (NOT EXISTS "${AFIRE_STB_VORBIS_C}")
    file(MAKE_DIRECTORY "${AFIRE_AUDIO_CODEC_DIR}")
    message(STATUS "Downloading stb_vorbis.c")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/nothings/stb/master/stb_vorbis.c"
            "${AFIRE_STB_VORBIS_C}"
            TLS_VERIFY ON
    )
endif ()
set(AFIRE_MINIMP3_H "${AFIRE_AUDIO_CODEC_DIR}/minimp3.h")
if (NOT EXISTS "${AFIRE_MINIMP3_H}")
    file(MAKE_DIRECTORY "${AFIRE_AUDIO_CODEC_DIR}")
    message(STATUS "Downloading minimp3.h")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/lieff/minimp3/master/minimp3.h"
            "${AFIRE_MINIMP3_H}"
            TLS_VERIFY ON
    )
endif ()
set(AFIRE_MINIMP3_EX_H "${AFIRE_AUDIO_CODEC_DIR}/minimp3_ex.h")
if (NOT EXISTS "${AFIRE_MINIMP3_EX_H}")
    file(MAKE_DIRECTORY "${AFIRE_AUDIO_CODEC_DIR}")
    message(STATUS "Downloading minimp3_ex.h")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/lieff/minimp3/master/minimp3_ex.h"
            "${AFIRE_MINIMP3_EX_H}"
            TLS_VERIFY ON
    )
endif ()

# UI font: must be a real TTF (many KB). Failed downloads often leave HTML or empty files.
set(AFIRE_UI_FONT_TTF "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/Roboto-Regular.ttf")
set(AFIRE_UI_FONT_MIN_BYTES 10000)

function (afire_try_download_roboto out_path)
    set(_urls
            "https://raw.githubusercontent.com/google/fonts/main/apache/roboto/static/Roboto-Regular.ttf"
            "https://cdn.jsdelivr.net/gh/google/fonts@main/apache/roboto/static/Roboto-Regular.ttf"
    )
    foreach (_url IN LISTS _urls)
        message(STATUS "Fetching Roboto-Regular.ttf …")
        file(DOWNLOAD "${_url}" "${out_path}"
                TLS_VERIFY ON
                STATUS _st
        )
        list(GET _st 0 _rc)
        if (_rc EQUAL 0 AND EXISTS "${out_path}")
            file(SIZE "${out_path}" _sz)
            if (_sz GREATER 10000)
                message(STATUS "Roboto-Regular.ttf OK (${_sz} bytes)")
                return()
            endif ()
            message(WARNING "Downloaded file too small (${_sz} bytes), removing and trying next mirror …")
            file(REMOVE "${out_path}")
        else ()
            list(LENGTH _st _slen)
            if (_slen GREATER 1)
                list(GET _st 1 _msg)
                message(WARNING "Download failed (code ${_rc}): ${_msg}")
            else ()
                message(WARNING "Download failed (code ${_rc})")
            endif ()
        endif ()
    endforeach ()
endfunction ()

set(AFIRE_UI_BOLD_FONT_TTF "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/Roboto-Bold.ttf")

function (afire_try_download_roboto_bold out_path)
    set(_urls
            "https://raw.githubusercontent.com/google/fonts/main/apache/roboto/static/Roboto-Bold.ttf"
            "https://cdn.jsdelivr.net/gh/google/fonts@main/apache/roboto/static/Roboto-Bold.ttf"
    )
    foreach (_url IN LISTS _urls)
        message(STATUS "Fetching Roboto-Bold.ttf …")
        file(DOWNLOAD "${_url}" "${out_path}"
                TLS_VERIFY ON
                STATUS _st
        )
        list(GET _st 0 _rc)
        if (_rc EQUAL 0 AND EXISTS "${out_path}")
            file(SIZE "${out_path}" _sz)
            if (_sz GREATER 10000)
                message(STATUS "Roboto-Bold.ttf OK (${_sz} bytes)")
                return()
            endif ()
            message(WARNING "Downloaded Roboto-Bold too small (${_sz} bytes), removing …")
            file(REMOVE "${out_path}")
        endif ()
    endforeach ()
endfunction ()

set(_afire_need_bold_font TRUE)
if (EXISTS "${AFIRE_UI_BOLD_FONT_TTF}")
    file(SIZE "${AFIRE_UI_BOLD_FONT_TTF}" _afire_bold_sz)
    if (_afire_bold_sz GREATER AFIRE_UI_FONT_MIN_BYTES)
        set(_afire_need_bold_font FALSE)
    else ()
        afire_path_for_log("${AFIRE_UI_BOLD_FONT_TTF}" _afire_bold_log_path)
        message(WARNING "Existing ${_afire_bold_log_path} is too small (${_afire_bold_sz} bytes); re-fetching …")
        file(REMOVE "${AFIRE_UI_BOLD_FONT_TTF}")
    endif ()
endif ()
if (_afire_need_bold_font)
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts")
    afire_try_download_roboto_bold("${AFIRE_UI_BOLD_FONT_TTF}")
endif ()
if (NOT EXISTS "${AFIRE_UI_BOLD_FONT_TTF}")
    message(STATUS "Afire: Roboto-Bold.ttf not present — UI bold will use faux stroke until the file is added or CMake can download it.")
endif ()

set(_afire_need_font TRUE)
if (EXISTS "${AFIRE_UI_FONT_TTF}")
    file(SIZE "${AFIRE_UI_FONT_TTF}" _afire_font_sz)
    if (_afire_font_sz GREATER AFIRE_UI_FONT_MIN_BYTES)
        set(_afire_need_font FALSE)
    else ()
        afire_path_for_log("${AFIRE_UI_FONT_TTF}" _afire_font_log_path)
        message(WARNING "Existing ${_afire_font_log_path} is too small (${_afire_font_sz} bytes); re-fetching …")
        file(REMOVE "${AFIRE_UI_FONT_TTF}")
    endif ()
endif ()
if (_afire_need_font)
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts")
    afire_try_download_roboto("${AFIRE_UI_FONT_TTF}")
endif ()
if (NOT EXISTS "${AFIRE_UI_FONT_TTF}")
    message(WARNING "Afire: Roboto-Regular.ttf is missing — UI overlay text will be disabled. "
            "Add a valid TTF to assets/fonts/ or fix network/TLS and re-run CMake.")
endif ()

# Mirror assets into the build tree so AfireDemo finds fonts when the working directory is the build folder.
set(AFIRE_BUILD_ASSETS_DIR "${CMAKE_CURRENT_BINARY_DIR}/afire_runtime_assets")
file(MAKE_DIRECTORY "${AFIRE_BUILD_ASSETS_DIR}/fonts")
file(MAKE_DIRECTORY "${AFIRE_BUILD_ASSETS_DIR}/materials")
file(MAKE_DIRECTORY "${AFIRE_BUILD_ASSETS_DIR}/screenshots")
file(MAKE_DIRECTORY "${AFIRE_BUILD_ASSETS_DIR}/recordings")
afire_mirror_path_if_changed(
        "${AFIRE_UI_FONT_TTF}" "${AFIRE_BUILD_ASSETS_DIR}/fonts/Roboto-Regular.ttf" "fonts/Roboto-Regular.ttf")
afire_mirror_path_if_changed(
        "${AFIRE_UI_BOLD_FONT_TTF}" "${AFIRE_BUILD_ASSETS_DIR}/fonts/Roboto-Bold.ttf" "fonts/Roboto-Bold.ttf")
# Prefer the copied file for the baked-in path when it exists (same bytes as source).
set(AFIRE_UI_FONT_PATH "${AFIRE_BUILD_ASSETS_DIR}/fonts/Roboto-Regular.ttf")
if (NOT EXISTS "${AFIRE_UI_FONT_PATH}")
    set(AFIRE_UI_FONT_PATH "${AFIRE_UI_FONT_TTF}")
endif ()
set(AFIRE_UI_BOLD_FONT_PATH "${AFIRE_BUILD_ASSETS_DIR}/fonts/Roboto-Bold.ttf")
if (NOT EXISTS "${AFIRE_UI_BOLD_FONT_PATH}")
    set(AFIRE_UI_BOLD_FONT_PATH "${AFIRE_UI_BOLD_FONT_TTF}")
endif ()

# Equirectangular sky HDRI for Sky demo (Poly Haven CC0; stb loads .hdr as LDR; mirrored into build assets).
set(AFIRE_SKY_TEX_NAME "equirect_sky_1k.hdr")
set(AFIRE_SKY_TEX_SRC "${CMAKE_CURRENT_SOURCE_DIR}/assets/textures/sky/${AFIRE_SKY_TEX_NAME}")
if (NOT EXISTS "${AFIRE_SKY_TEX_SRC}")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/textures/sky")
    message(STATUS "Downloading Poly Haven 1k equirect HDR for sky demo")
    file(DOWNLOAD
            "https://dl.polyhaven.org/file/ph-assets/HDRIs/hdr/1k/kloofendal_43d_clear_1k.hdr"
            "${AFIRE_SKY_TEX_SRC}"
            TLS_VERIFY ON
    )
endif ()
file(MAKE_DIRECTORY "${AFIRE_BUILD_ASSETS_DIR}/textures/sky")
afire_mirror_path_if_changed(
        "${AFIRE_SKY_TEX_SRC}" "${AFIRE_BUILD_ASSETS_DIR}/textures/sky/${AFIRE_SKY_TEX_NAME}" "textures/sky/${AFIRE_SKY_TEX_NAME}")
set(AFIRE_SKY_TEXTURE_PATH "${AFIRE_BUILD_ASSETS_DIR}/textures/sky/${AFIRE_SKY_TEX_NAME}")
if (NOT EXISTS "${AFIRE_SKY_TEXTURE_PATH}")
    set(AFIRE_SKY_TEXTURE_PATH "${AFIRE_SKY_TEX_SRC}")
endif ()

# Outdoor sunset HDRI for glTF PBR showcase (Poly Haven CC0; float .hdr via StbHdrFloatTextureLoader).
set(AFIRE_STUDIO_HDR_NAME "venice_sunset_1k.hdr")
set(AFIRE_STUDIO_HDR_SRC "${CMAKE_CURRENT_SOURCE_DIR}/assets/textures/sky/${AFIRE_STUDIO_HDR_NAME}")
if (NOT EXISTS "${AFIRE_STUDIO_HDR_SRC}")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/textures/sky")
    message(STATUS "Downloading Poly Haven Venice sunset HDR for glTF samples demo")
    file(DOWNLOAD
            "https://dl.polyhaven.org/file/ph-assets/HDRIs/hdr/1k/venice_sunset_1k.hdr"
            "${AFIRE_STUDIO_HDR_SRC}"
            TLS_VERIFY ON
    )
endif ()
afire_mirror_path_if_changed(
        "${AFIRE_STUDIO_HDR_SRC}" "${AFIRE_BUILD_ASSETS_DIR}/textures/sky/${AFIRE_STUDIO_HDR_NAME}"
        "textures/sky/${AFIRE_STUDIO_HDR_NAME}")
set(AFIRE_STUDIO_HDR_PATH "${AFIRE_BUILD_ASSETS_DIR}/textures/sky/${AFIRE_STUDIO_HDR_NAME}")
if (NOT EXISTS "${AFIRE_STUDIO_HDR_PATH}")
    set(AFIRE_STUDIO_HDR_PATH "${AFIRE_STUDIO_HDR_SRC}")
endif ()

set(AFIRE_CGLTF_DIR "${CMAKE_BINARY_DIR}/_deps/afire_cgltf")
set(AFIRE_CGLTF_H "${AFIRE_CGLTF_DIR}/cgltf.h")
if (NOT EXISTS "${AFIRE_CGLTF_H}")
    file(MAKE_DIRECTORY "${AFIRE_CGLTF_DIR}")
    message(STATUS "Downloading cgltf.h")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/jkuhlmann/cgltf/master/cgltf.h"
            "${AFIRE_CGLTF_H}"
            TLS_VERIFY ON
    )
endif ()

# Khronos "Damaged Helmet" (glTF-Sample-Assets), glTF-Binary — widely used PBR test model.
set(AFIRE_DAMAGED_HELMET_GLB "${CMAKE_CURRENT_SOURCE_DIR}/assets/models/DamagedHelmet.glb")
if (NOT EXISTS "${AFIRE_DAMAGED_HELMET_GLB}")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/models")
    message(STATUS "Downloading Khronos glTF-Sample-Assets DamagedHelmet.glb")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/DamagedHelmet/glTF-Binary/DamagedHelmet.glb"
            "${AFIRE_DAMAGED_HELMET_GLB}"
            TLS_VERIFY ON
    )
endif ()

# Khronos "Sheen Chair" (KHR_materials_sheen sample; we render base color + lit shading only).
set(AFIRE_SHEEN_CHAIR_GLB "${CMAKE_CURRENT_SOURCE_DIR}/assets/models/SheenChair.glb")
if (NOT EXISTS "${AFIRE_SHEEN_CHAIR_GLB}")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/models")
    message(STATUS "Downloading Khronos glTF-Sample-Assets SheenChair.glb")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/SheenChair/glTF-Binary/SheenChair.glb"
            "${AFIRE_SHEEN_CHAIR_GLB}"
            TLS_VERIFY ON
    )
endif ()

# Khronos Fox — skinned mesh with Walk / Run / Survey animations (ThreeDDemo uses Walk).
set(AFIRE_FOX_GLB "${CMAKE_CURRENT_SOURCE_DIR}/assets/models/Fox.glb")
if (NOT EXISTS "${AFIRE_FOX_GLB}")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/models")
    message(STATUS "Downloading Khronos glTF-Sample-Models Fox.glb")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Models/main/2.0/Fox/glTF-Binary/Fox.glb"
            "${AFIRE_FOX_GLB}"
            TLS_VERIFY ON
    )
endif ()

# Khronos CesiumMan — skinned walking robot (CharacterCamera demo; glTF-Sample-Assets).
set(AFIRE_CESIUM_MAN_GLB "${CMAKE_CURRENT_SOURCE_DIR}/assets/models/CesiumMan.glb")
if (NOT EXISTS "${AFIRE_CESIUM_MAN_GLB}")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/models")
    message(STATUS "Downloading Khronos glTF-Sample-Assets CesiumMan.glb")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/CesiumMan/glTF-Binary/CesiumMan.glb"
            "${AFIRE_CESIUM_MAN_GLB}"
            TLS_VERIFY ON
    )
endif ()

# Khronos Car Concept — PBR concept car (Time of Day demo; glTF-Sample-Assets).
set(AFIRE_CAR_CONCEPT_GLB "${CMAKE_CURRENT_SOURCE_DIR}/assets/models/CarConcept.glb")
set(AFIRE_CAR_CONCEPT_GLB_MIN_BYTES 11000000)
set(_afire_car_concept_needs_download FALSE)
if (NOT EXISTS "${AFIRE_CAR_CONCEPT_GLB}")
    set(_afire_car_concept_needs_download TRUE)
else ()
    file(SIZE "${AFIRE_CAR_CONCEPT_GLB}" _afire_car_concept_glb_bytes)
    if (_afire_car_concept_glb_bytes LESS AFIRE_CAR_CONCEPT_GLB_MIN_BYTES)
        message(WARNING "CarConcept.glb appears truncated (${_afire_car_concept_glb_bytes} bytes); re-downloading")
        file(REMOVE "${AFIRE_CAR_CONCEPT_GLB}")
        set(_afire_car_concept_needs_download TRUE)
    endif ()
endif ()
if (_afire_car_concept_needs_download)
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/models")
    message(STATUS "Downloading Khronos glTF-Sample-Assets CarConcept.glb")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/CarConcept/glTF-Binary/CarConcept.glb"
            "${AFIRE_CAR_CONCEPT_GLB}"
            TLS_VERIFY ON
    )
endif ()
unset(_afire_car_concept_needs_download)
unset(_afire_car_concept_glb_bytes)

# Khronos Avocado (Draco) — KHR_draco_mesh_compression display test asset.
set(AFIRE_AVOCADO_DRACO_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets/models/AvocadoDraco")
set(AFIRE_AVOCADO_DRACO_GLTF "${AFIRE_AVOCADO_DRACO_DIR}/Avocado.gltf")
if (NOT EXISTS "${AFIRE_AVOCADO_DRACO_GLTF}")
    file(MAKE_DIRECTORY "${AFIRE_AVOCADO_DRACO_DIR}")
    message(STATUS "Downloading Khronos glTF-Sample-Assets Avocado (Draco)")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/Avocado/glTF-Draco/Avocado.gltf"
            "${AFIRE_AVOCADO_DRACO_GLTF}"
            TLS_VERIFY ON
    )
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/Avocado/glTF-Draco/Avocado.bin"
            "${AFIRE_AVOCADO_DRACO_DIR}/Avocado.bin"
            TLS_VERIFY ON
    )
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/Avocado/glTF-Draco/Avocado_baseColor.png"
            "${AFIRE_AVOCADO_DRACO_DIR}/Avocado_baseColor.png"
            TLS_VERIFY ON
    )
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/Avocado/glTF-Draco/Avocado_roughnessMetallic.png"
            "${AFIRE_AVOCADO_DRACO_DIR}/Avocado_roughnessMetallic.png"
            TLS_VERIFY ON
    )
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/Avocado/glTF-Draco/Avocado_normal.png"
            "${AFIRE_AVOCADO_DRACO_DIR}/Avocado_normal.png"
            TLS_VERIFY ON
    )
endif ()

# Khronos MeshoptCubeTest — EXT/KHR_meshopt_compression display test asset.
set(AFIRE_MESHOPT_CUBE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets/models/MeshoptCubeTest")
set(AFIRE_MESHOPT_CUBE_GLTF "${AFIRE_MESHOPT_CUBE_DIR}/MeshoptCubeTest.gltf")
if (NOT EXISTS "${AFIRE_MESHOPT_CUBE_GLTF}")
    file(MAKE_DIRECTORY "${AFIRE_MESHOPT_CUBE_DIR}")
    message(STATUS "Downloading Khronos glTF-Sample-Assets MeshoptCubeTest")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/MeshoptCubeTest/glTF/MeshoptCubeTest.gltf"
            "${AFIRE_MESHOPT_CUBE_GLTF}"
            TLS_VERIFY ON
    )
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/MeshoptCubeTest/glTF/MeshoptCubeTest.bin"
            "${AFIRE_MESHOPT_CUBE_DIR}/MeshoptCubeTest.bin"
            TLS_VERIFY ON
    )
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/MeshoptCubeTest/glTF/MeshoptCubeTestFallback.bin"
            "${AFIRE_MESHOPT_CUBE_DIR}/MeshoptCubeTestFallback.bin"
            TLS_VERIFY ON
    )
endif ()

find_package(Vulkan REQUIRED)

find_program(GLSLANG_VALIDATOR glslangValidator
        HINTS "$ENV{VULKAN_SDK}/bin" "$ENV{VULKAN_SDK}/macOS/bin"
        DOC "Khronos glslangValidator (SPIR-V compiler)")

if (NOT GLSLANG_VALIDATOR)
    message(FATAL_ERROR "glslangValidator not found. Install the Vulkan SDK and ensure VULKAN_SDK is set.")
endif ()

set(SHADER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/shaders)
set(SPV_DIR ${CMAKE_CURRENT_BINARY_DIR}/shaders)
file(MAKE_DIRECTORY ${SPV_DIR})

set(SHADER_SOURCES
        ${SHADER_DIR}/scene.vert
        ${SHADER_DIR}/scene_instanced.vert
        ${SHADER_DIR}/scene.frag
        ${SHADER_DIR}/shadow_depth.vert
        ${SHADER_DIR}/shadow_depth_instanced.vert
        ${SHADER_DIR}/particle.vert
        ${SHADER_DIR}/particle.frag
        ${SHADER_DIR}/sprite.vert
        ${SHADER_DIR}/sprite.frag
        ${SHADER_DIR}/text.vert
        ${SHADER_DIR}/text.frag
        ${SHADER_DIR}/ui_solid.vert
        ${SHADER_DIR}/ui_solid.frag
        ${SHADER_DIR}/ui_sprite.vert
        ${SHADER_DIR}/ui_sprite.frag
        ${SHADER_DIR}/tonemap.vert
        ${SHADER_DIR}/tonemap.frag
        ${SHADER_DIR}/post_process.frag
        ${SHADER_DIR}/water.vert
        ${SHADER_DIR}/water.frag
        ${SHADER_DIR}/foliage.vert
        ${SHADER_DIR}/foliage.frag
        ${SHADER_DIR}/decal.vert
        ${SHADER_DIR}/decal.frag
)
set(SPV_FILES "")
foreach (SHADER ${SHADER_SOURCES})
    get_filename_component(NAME_WE ${SHADER} NAME_WE)
    get_filename_component(EXT ${SHADER} EXT)
    string(SUBSTRING ${EXT} 1 -1 EXT_NO_DOT)
    set(SPV ${SPV_DIR}/${NAME_WE}.${EXT_NO_DOT}.spv)
    add_custom_command(
            OUTPUT ${SPV}
            COMMAND ${CMAKE_COMMAND} -E make_directory ${SPV_DIR}
            COMMAND ${GLSLANG_VALIDATOR} -V --target-env vulkan1.0 -I${SHADER_DIR} ${SHADER} -o ${SPV}
            DEPENDS ${SHADER} ${SHADER_DIR}/clustered_lights.glsl ${SHADER_DIR}/equirect.glsl ${SHADER_DIR}/decal_push.glsl ${SHADER_DIR}/gerstner_wave.glsl ${SHADER_DIR}/ibl.glsl ${SHADER_DIR}/punctual_shadows.glsl ${SHADER_DIR}/scene_push.glsl ${SHADER_DIR}/mesh_instance.glsl ${SHADER_DIR}/scene_ubo.glsl ${SHADER_DIR}/scene_screen.glsl ${SHADER_DIR}/post_common.glsl ${SHADER_DIR}/water_push.glsl ${SHADER_DIR}/water_screen.glsl ${SHADER_DIR}/water_background.glsl ${SHADER_DIR}/water_detail.glsl ${SHADER_DIR}/water_foam.glsl ${SHADER_DIR}/water_ssr.glsl ${SHADER_DIR}/water_reflection.glsl ${SHADER_DIR}/water_sun_shadow.glsl ${SHADER_DIR}/color_space.glsl ${SHADER_DIR}/foliage_instance.glsl ${SHADER_DIR}/wind.glsl
            COMMENT "SPIR-V: ${NAME_WE}.${EXT_NO_DOT}"
            VERBATIM
    )
    list(APPEND SPV_FILES ${SPV})
endforeach ()

add_custom_target(AfireShaders DEPENDS ${SPV_FILES})

set(AFIRE_ASSETS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets")
file(MAKE_DIRECTORY "${AFIRE_ASSETS_DIR}/audio")
file(MAKE_DIRECTORY "${AFIRE_BUILD_ASSETS_DIR}/audio")
set(AFIRE_MAZE_WAV_SRC "${AFIRE_ASSETS_DIR}/audio/maze.wav")
if (EXISTS "${AFIRE_MAZE_WAV_SRC}")
    file(COPY "${AFIRE_MAZE_WAV_SRC}" DESTINATION "${AFIRE_BUILD_ASSETS_DIR}/audio")
endif ()
file(MAKE_DIRECTORY "${AFIRE_ASSETS_DIR}/textures/terrain")
file(MAKE_DIRECTORY "${AFIRE_BUILD_ASSETS_DIR}/textures/terrain")
# Terrain albedo: prefer committed terrain/*.png; seed from Kenney retro tiles when absent.
set(AFIRE_TERRAIN_SOIL_SRC "${AFIRE_ASSETS_DIR}/textures/terrain/soil_albedo.png")
if (NOT EXISTS "${AFIRE_TERRAIN_SOIL_SRC}")
    set(_afire_terrain_soil_seed "${AFIRE_ASSETS_DIR}/textures/floor_ground_dirt.png")
    if (EXISTS "${_afire_terrain_soil_seed}")
        file(COPY "${_afire_terrain_soil_seed}" DESTINATION "${AFIRE_ASSETS_DIR}/textures/terrain")
        file(RENAME "${AFIRE_ASSETS_DIR}/textures/terrain/floor_ground_dirt.png" "${AFIRE_TERRAIN_SOIL_SRC}")
    endif ()
endif ()
set(AFIRE_TERRAIN_ALBEDO_SRC "${AFIRE_ASSETS_DIR}/textures/terrain/ground_albedo.png")
if (NOT EXISTS "${AFIRE_TERRAIN_ALBEDO_SRC}")
    set(_afire_terrain_ground_seed "${AFIRE_ASSETS_DIR}/textures/floor_ground_grass_overlay.png")
    if (EXISTS "${_afire_terrain_ground_seed}")
        file(COPY "${_afire_terrain_ground_seed}" DESTINATION "${AFIRE_ASSETS_DIR}/textures/terrain")
        file(RENAME "${AFIRE_ASSETS_DIR}/textures/terrain/floor_ground_grass_overlay.png" "${AFIRE_TERRAIN_ALBEDO_SRC}")
    endif ()
endif ()
afire_mirror_path_if_changed(
        "${AFIRE_TERRAIN_SOIL_SRC}" "${AFIRE_BUILD_ASSETS_DIR}/textures/terrain/soil_albedo.png"
        "textures/terrain/soil_albedo.png")
afire_mirror_path_if_changed(
        "${AFIRE_TERRAIN_ALBEDO_SRC}" "${AFIRE_BUILD_ASSETS_DIR}/textures/terrain/ground_albedo.png"
        "textures/terrain/ground_albedo.png")
# Kenney / demo textures and sprite packs — mirrored beside the binary for runtime path fallbacks.
afire_mirror_path_if_changed("${AFIRE_ASSETS_DIR}/textures" "${AFIRE_BUILD_ASSETS_DIR}/textures" "textures_tree")
foreach (_afire_sprite_pack IN ITEMS kenney_simplified-platformer-pack kenney_tiny-dungeon kenney)
    set(_afire_sprite_src "${AFIRE_ASSETS_DIR}/sprites/${_afire_sprite_pack}")
    afire_mirror_path_if_changed(
            "${_afire_sprite_src}" "${AFIRE_BUILD_ASSETS_DIR}/sprites/${_afire_sprite_pack}"
            "sprites/${_afire_sprite_pack}")
endforeach ()

file(MAKE_DIRECTORY "${AFIRE_ASSETS_DIR}/scenes")
file(MAKE_DIRECTORY "${AFIRE_ASSETS_DIR}/prefabs")
file(MAKE_DIRECTORY "${AFIRE_BUILD_ASSETS_DIR}/scenes")
file(MAKE_DIRECTORY "${AFIRE_BUILD_ASSETS_DIR}/prefabs")
file(MAKE_DIRECTORY "${AFIRE_BUILD_ASSETS_DIR}/vfx")
afire_mirror_tree_contents_if_changed(
        "${AFIRE_ASSETS_DIR}/scenes" "${AFIRE_BUILD_ASSETS_DIR}/scenes" "scenes_tree")
afire_mirror_path_if_changed(
        "${AFIRE_ASSETS_DIR}/project.afire" "${AFIRE_BUILD_ASSETS_DIR}/project.afire" "project.afire")
afire_mirror_tree_contents_if_changed(
        "${AFIRE_ASSETS_DIR}/prefabs" "${AFIRE_BUILD_ASSETS_DIR}/prefabs" "prefabs_tree")
afire_mirror_tree_contents_if_changed(
        "${AFIRE_ASSETS_DIR}/vfx" "${AFIRE_BUILD_ASSETS_DIR}/vfx" "vfx_tree")
file(MAKE_DIRECTORY "${AFIRE_ASSETS_DIR}/water")
afire_mirror_tree_contents_if_changed(
        "${AFIRE_ASSETS_DIR}/water" "${AFIRE_BUILD_ASSETS_DIR}/water" "water_tree")

# Kenney CC0 — Simplified Platformer character (idle + walk frames), merged horizontally in Platformer2D demo.
set(AFIRE_KENNEY_PLATFORMER_DIR "${AFIRE_ASSETS_DIR}/sprites/kenney")
file(MAKE_DIRECTORY "${AFIRE_KENNEY_PLATFORMER_DIR}")
set(_kenney_chr_base "https://raw.githubusercontent.com/kefik/kenney/master/SimplifiedPlatformer/Characters")
foreach (_kenney_pf IN ITEMS platformChar_idle.png platformChar_walk1.png platformChar_walk2.png)
    set(_kenney_dst "${AFIRE_KENNEY_PLATFORMER_DIR}/${_kenney_pf}")
    if (NOT EXISTS "${_kenney_dst}")
        message(STATUS "Downloading Kenney platformer character ${_kenney_pf} …")
        file(DOWNLOAD "${_kenney_chr_base}/${_kenney_pf}" "${_kenney_dst}" TLS_VERIFY ON STATUS _ks)
        list(GET _ks 0 _krc)
        if (NOT _krc EQUAL 0)
            message(WARNING "Kenney download failed for ${_kenney_pf} — Platformer2D will use procedural placeholder.")
        endif ()
    endif ()
endforeach ()
afire_mirror_path_if_changed(
        "${AFIRE_KENNEY_PLATFORMER_DIR}" "${AFIRE_BUILD_ASSETS_DIR}/sprites/kenney" "sprites/kenney")

option(AFIRE_ENABLE_IMGUI "Integrate Dear ImGui (docking branch) for immediate-mode tool UI" ON)

# Machine-local absolute paths expand here only (under CMAKE_BINARY_DIR); never commit the output — see docs/PATHS_AND_PRIVACY.md.
configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/cmake/afire_config.hpp.in
        ${CMAKE_CURRENT_BINARY_DIR}/include/afire/config.hpp
        @ONLY
)

# If the link step fails with undefined AnimatorComponent / SkinnedMeshComponent / Skeleton /
# TryLoadSkinnedCharacterFromGltf, the build tree is stale: re-run CMake (CLion: Reload CMake Project).
# Shell demos ship with AfireDemo; slim editor/game builds omit these (AFIRE_BUILD_ENGINE_DEMOS=OFF).
set(AFIRE_ENGINE_DEMO_SOURCES
        src/afire/demo/DemoAssetLoad.cpp
        src/afire/demo/DemoFoundation.cpp
        src/afire/demo/DemoCatalog.cpp
        src/afire/demo/DemoHelpHud.cpp
        src/afire/demo/DemoGuiFrame.cpp
        src/afire/demo/AfireShellDemo.cpp
        src/afire/demo/ShellDemoSceneUtil.cpp
        src/afire/demo/ThreeDDemo.cpp
        src/afire/demo/ToonShadingDemo.cpp
        src/afire/demo/MaterialShowcase3DDemo.cpp
        src/afire/demo/MaterialLibraryWorkflow.cpp
        src/afire/demo/TimeOfDayDemo.cpp
        src/afire/demo/SkyDemo.cpp
        src/afire/demo/TerrainDemo.cpp
        src/afire/demo/VfxShowcaseDemo.cpp
        src/afire/demo/VfxShowcase2DDemo.cpp
        src/afire/demo/AfirePixAtlasLoad.cpp
        src/afire/demo/AfirePixShowcase2DDemo.cpp
        src/afire/demo/GameFlow2DProductPathDemo.cpp
        src/afire/demo/FoliageWindDemo.cpp
        src/afire/demo/GrassFieldTerrainDemo.cpp
        src/afire/demo/SkinnedMultiMaterial3DDemo.cpp
        src/afire/demo/CharacterCameraDemo.cpp
        src/afire/demo/BroadPhase2DDemo.cpp
        src/afire/demo/Platformer2DDemo.cpp
        src/afire/demo/platformer2d/Platformer2DBulletPool.cpp
        src/afire/demo/platformer2d/Platformer2DExplosionFx.cpp
        src/afire/demo/platformer2d/Platformer2DHealthHud.cpp
        src/afire/demo/platformer2d/Platformer2DEnemySquad.cpp
        src/afire/demo/platformer2d/Platformer2DPlayerCombat.cpp
        src/afire/demo/platformer2d/Platformer2DLevelPipeline.cpp
        src/afire/demo/platformer2d/Platformer2DSpawnHost.cpp
        src/afire/demo/Connect3Demo.cpp
        src/afire/demo/Tetris2DDemo.cpp
        src/afire/demo/SpaceInvaders2DDemo.cpp
        src/afire/demo/RenderLayers2DDemo.cpp
        src/afire/demo/TilemapShowcase2DDemo.cpp
        src/afire/demo/PhysicsBallThrow3DDemo.cpp
        src/afire/demo/PhysicsShowcase3DDemo.cpp
        src/afire/demo/ForgeShowcase3DDemo.cpp
        src/afire/demo/Maze3DDemo.cpp
        src/afire/demo/SteeringShowcase3DDemo.cpp
        src/afire/demo/SceneEditor3DDemo.cpp
        src/afire/demo/ImGuiShowcaseDemo.cpp
        src/afire/demo/GltfSamples3DDemo.cpp
        src/afire/demo/ModelViewer3DDemo.cpp
        src/afire/demo/WaterLakeDemo.cpp
)

set(AFIRE_ENGINE_EDITOR_SOURCES
        src/afire/demo/DemoGuiFrame.cpp
        src/afire/editor/EditorSelection.cpp
        src/afire/editor/EditorProject.cpp
        src/afire/editor/EditorUiFont.cpp
        src/afire/editor/EditorApplication.cpp
        src/afire/editor/EditorDefaultLayout.cpp
        src/afire/editor/EditorViewport.cpp
        src/afire/editor/EditorCommandStack.cpp
        src/afire/editor/commands/SetTransformCommand.cpp
        src/afire/editor/commands/SetPointLightCommand.cpp
        src/afire/editor/commands/SetParticleEmitterCommand.cpp
        src/afire/editor/commands/SetVfxPlayerCommand.cpp
        src/afire/editor/commands/SetMeshAlbedoCommand.cpp
        src/afire/editor/commands/SetMaterialInspectorCommand.cpp
        src/afire/editor/commands/SetLevelPortalCommand.cpp
        src/afire/editor/commands/SetHitscanWeapon3DCommand.cpp
        src/afire/editor/commands/SetGameObjectNameCommand.cpp
        src/afire/editor/commands/CreateGameObjectCommand.cpp
        src/afire/editor/commands/DestroyGameObjectCommand.cpp
        src/afire/editor/commands/DuplicateGameObjectCommand.cpp
        src/afire/editor/commands/SetGameObjectParentCommand.cpp
        src/afire/editor/hierarchy/HierarchySceneSnapshot.cpp
        src/afire/editor/hierarchy/EditorHierarchyActions.cpp
        src/afire/editor/EditorTextureCatalog.cpp
        src/afire/editor/inspector/InspectorMath.cpp
        src/afire/editor/inspector/InspectorUiBuilder.cpp
        src/afire/editor/inspector/InspectorWidgetRegistry.cpp
        src/afire/editor/inspector/widgets/TransformInspectorWidget.cpp
        src/afire/editor/inspector/widgets/MeshInspectorWidget.cpp
        src/afire/editor/inspector/widgets/PointLightInspectorWidget.cpp
        src/afire/editor/inspector/widgets/ParticleEmitterInspectorWidget.cpp
        src/afire/editor/inspector/widgets/VfxPlayerInspectorWidget.cpp
        src/afire/editor/inspector/widgets/MaterialInspectorWidget.cpp
        src/afire/editor/inspector/widgets/LevelPortalInspectorWidget.cpp
        src/afire/editor/inspector/widgets/HitscanWeapon3DInspectorWidget.cpp
        src/afire/editor/panels/HierarchyPanel.cpp
        src/afire/editor/panels/InspectorPanel.cpp
        src/afire/editor/panels/ProjectBrowserPanel.cpp
        src/afire/editor/panels/EditorDockShell.cpp
        src/afire/demo/AfireEditorDemo.cpp
        src/afire/editor/EditorGame.cpp
)

set(AFIRE_ENGINE_SOURCES
        src/Engine.cpp
        src/afire/engine/EngineContext.cpp
        src/afire/engine/GlfwInput.cpp
        src/afire/core/SimulationRng.cpp
        src/afire/ecs/GameObject.cpp
        src/afire/ecs/GameObjectQuery.cpp
        src/afire/ecs/components/core/TransformComponent.cpp
        src/afire/ecs/components/rendering/MeshComponent.cpp
        src/afire/ecs/components/rendering/SpriteComponent.cpp
        src/afire/ecs/components/animation/SpriteAnimatorComponent.cpp
        src/afire/ecs/components/animation/Sprite2DCharacterAnimFsmComponent.cpp
        src/afire/ecs/components/animation/Character3DAnimFsmComponent.cpp
        src/afire/ecs/components/rendering/TilemapComponent.cpp
        src/afire/ecs/components/tilemap/TilemapGameplayGridComponent.cpp
        src/afire/ecs/components/tilemap/TilemapTileAnimatorComponent.cpp
        src/afire/ecs/components/tilemap/TilemapAutotileComponent.cpp
        src/afire/ecs/components/tilemap/TilemapObjectLayerComponent.cpp
        src/afire/ecs/components/tilemap/TilemapObjectSpawnComponent.cpp
        src/afire/ecs/components/tilemap/TilemapObjectGizmoComponent.cpp
        src/afire/ecs/components/tilemap/TilemapMapSourceComponent.cpp
        src/afire/scene/tilemap/TilemapObjectQuery.cpp
        src/afire/scene/tilemap/TilemapObjectSpawnRegistry.cpp
        src/afire/scene/tilemap/TilemapFileResolve.cpp
        src/afire/scene/tilemap/TmxImporter.cpp
        src/afire/scene/tilemap/TilemapDocumentApply.cpp
        src/afire/scene/tilemap/KenneyTinyDungeonGameplay.cpp
        src/afire/scene/tilemap/TileGameplayProperties.cpp
        src/afire/scene/tilemap/TilemapGameplayPlacement.cpp
        src/afire/scene/tilemap/TilemapDerivedDataRebake.cpp
        src/afire/scene/tilemap/TilemapDocumentCapture.cpp
        src/afire/scene/tilemap/TilemapDocumentSerializer.cpp
        src/afire/scene/tilemap/TilemapBrush.cpp
        src/afire/scene/tilemap/TilemapEditRevision.cpp
        src/afire/scene/tilemap/TilemapEditSession.cpp
        src/afire/scene/tilemap/TilemapEditValidator.cpp
        src/afire/scene/tilemap/TilemapAfireMapExporter.cpp
        src/afire/scene/tilemap/TilemapPick.cpp
        src/afire/scene/tilemap/Tileset.cpp
        src/afire/scene/tilemap/TilemapLayerSort.cpp
        src/afire/scene/tilemap/TilemapGameplayRules.cpp
        src/afire/scene/tilemap/TilemapGameplayGrid.cpp
        src/afire/scene/tilemap/TilemapGameplayGridBake.cpp
        src/afire/scene/tilemap/TilemapGridCoordinates.cpp
        src/afire/scene/tilemap/TileAnimationResolve.cpp
        src/afire/scene/tilemap/TileAutotileBake.cpp
        src/afire/ecs/components/rendering/MaterialComponent.cpp
        src/afire/ecs/components/rendering/MultiMaterialComponent.cpp
        src/afire/ecs/components/lighting/PointLightComponent.cpp
        src/afire/ecs/components/lighting/PointLight2DComponent.cpp
        src/afire/ecs/components/lighting/DirectionalLightComponent.cpp
        src/afire/ecs/components/lighting/SpotLightComponent.cpp
        src/afire/ecs/components/camera/CameraComponent.cpp
        src/afire/ecs/components/camera/Camera2DComponent.cpp
        src/afire/ecs/components/camera/Camera2DRigComponent.cpp
        src/afire/ecs/components/camera/ScreenShakeComponent.cpp
        src/afire/ecs/components/camera/CameraFollow3DComponent.cpp
        src/afire/ecs/components/camera/SpringArm3DComponent.cpp
        src/afire/ecs/components/rendering/SkinnedMeshComponent.cpp
        src/afire/ecs/components/animation/AnimationEventReceiverComponent.cpp
        src/afire/ecs/components/animation/AnimationEventVfxComponent.cpp
        src/afire/ecs/components/animation/SpriteAnimationEventReceiverComponent.cpp
        src/afire/ecs/components/animation/SpriteAnimationEventVfxComponent.cpp
        src/afire/ecs/components/animation/RootMotionComponent.cpp
        src/afire/ecs/components/animation/AttachmentSocketComponent.cpp
        src/afire/ecs/components/animation/SkeletonDebugDrawComponent.cpp
        src/afire/ecs/components/animation/AnimatorComponent.cpp
        src/afire/ecs/components/physics/CollisionComponent.cpp
        src/afire/ecs/components/ai/NavMeshAgentComponent.cpp
        src/afire/ecs/components/ai/GridNavAgent2DComponent.cpp
        src/afire/ecs/components/ai/GridPathFollower2DComponent.cpp
        src/afire/ecs/components/input/InputActionMapComponent.cpp
        src/afire/ecs/components/input/PlayerInputComponent.cpp
        src/afire/input/InputReplayRingBuffer.cpp
        src/afire/ecs/components/script/ScriptSignalListenerComponent.cpp
        src/afire/input/InputAction.cpp
        src/afire/input/KeyboardInputBindings.cpp
        src/afire/input/GamepadInputBindings.cpp
        src/afire/scene/tilemap/TilemapObjectLayerCatalog.cpp
        src/afire/ecs/components/rendering/ParallaxLayerComponent.cpp
        src/afire/ecs/components/physics/2d/PolygonCollider2DComponent.cpp
        src/afire/ecs/components/physics/2d/TriggerVolume2DComponent.cpp
        src/afire/ecs/components/physics/2d/Hurtbox2DComponent.cpp
        src/afire/ecs/components/physics/2d/Projectile2DComponent.cpp
        src/afire/ecs/components/camera/CameraBounds2DComponent.cpp
        src/afire/ecs/components/physics/3d/TriggerVolume3DComponent.cpp
        src/afire/animation/Skeleton.cpp
        src/afire/animation/SkeletonPaletteCacheKey.cpp
        src/afire/animation/SkeletonPaletteCache.cpp
        src/afire/animation/LocomotionClipSet.cpp
        src/afire/animation/AnimBlend1D.cpp
        src/afire/animation/locomotion/LocomotionPlanarSample.cpp
        src/afire/animation/locomotion/PlanarLocomotionKinematicsProvider.cpp
        src/afire/animation/locomotion/DirectionalLocomotionClipCatalog.cpp
        src/afire/animation/locomotion/SpeedOnlyLocomotionStrategy.cpp
        src/afire/animation/locomotion/CardinalDirectionMixer.cpp
        src/afire/animation/locomotion/DirectionalLocomotionStrategy.cpp
        src/afire/animation/locomotion/TurnInPlaceController.cpp
        src/afire/animation/locomotion/LocomotionPlaybackApplicator.cpp
        src/afire/animation/locomotion/LocomotionController.cpp
        src/afire/animation/combat/CombatActionTimeline.cpp
        src/afire/animation/combat/CombatGraphTransitionPolicy.cpp
        src/afire/animation/combat/CombatGraphRunner.cpp
        src/afire/animation/combat/Character3DCombatGraphDriver.cpp
        src/afire/animation/RootMotionJointResolver.cpp
        src/afire/animation/RootMotionApplicator.cpp
        src/afire/animation/RootMotionSampler.cpp
        src/afire/scene/camera/FlyCamera.cpp
        src/afire/scene/camera/Camera2D.cpp
        src/afire/scene/camera/WorldSpaceScreenProject.cpp
        src/afire/scene/camera/Camera.cpp
        src/afire/scene/camera/CharacterCameraRig.cpp
        # scene/core — world runtime + facets
        src/afire/scene/core/GameWorld.cpp
        src/afire/scene/core/GameWorldEntityGraph.cpp
        src/afire/scene/core/SceneEntityRef.cpp
        src/afire/scene/core/GameWorldAssetStore.cpp
        src/afire/scene/core/GameWorldPresentation.cpp
        src/afire/scene/core/GameWorldFacets.cpp
        src/afire/scene/core/world/WorldAssets.cpp
        src/afire/scene/core/world/WorldQuery.cpp
        src/afire/scene/foliage/WindSettings.cpp
        src/afire/scene/foliage/WindFrameState.cpp
        src/afire/scene/foliage/WindSubsystem.cpp
        src/afire/scene/foliage/GrassBladeMesh.cpp
        src/afire/scene/foliage/GrassFoliageAlbedoTexture.cpp
        src/afire/scene/foliage/FoliageSceneCollector.cpp
        src/afire/scene/foliage/GrassChunkCoordinate.cpp
        src/afire/scene/foliage/GrassFieldBounds.cpp
        src/afire/scene/foliage/GrassTerrainSurfaceProbe.cpp
        src/afire/scene/foliage/GrassChunkNeighborhood.cpp
        src/afire/scene/foliage/GrassChunkScatterBuilder.cpp
        src/afire/scene/foliage/GrassChunkScatterSettings.cpp
        src/afire/scene/foliage/GrassFieldChunkCache.cpp
        src/afire/scene/foliage/GrassFieldChunkDistanceSort.cpp
        src/afire/scene/foliage/GrassFieldStreamingPolicy.cpp
        src/afire/scene/foliage/GrassFieldInstanceDistanceSort.cpp
        src/afire/scene/foliage/GrassChunkFrustumCull.cpp
        src/afire/scene/foliage/GrassInstanceTintGenerator.cpp
        src/afire/ecs/components/foliage/WindEnvironmentComponent.cpp
        src/afire/ecs/components/foliage/FoliageInstancedMeshComponent.cpp
        src/afire/ecs/components/rendering/RigidMeshInstancedBatchComponent.cpp
        src/afire/ecs/components/rendering/MeshLodComponent.cpp
        src/afire/ecs/components/foliage/GrassFieldComponent.cpp
        src/afire/scene/assets/GameWorldAssetCache.cpp
        src/afire/scene/query/SpatialMath.cpp
        src/afire/scene/spatial/BvhTree.cpp
        src/afire/scene/spatial/OctTree.cpp
        src/afire/scene/spatial/QuadTree.cpp
        src/afire/scene/spatial/SpatialBoundsUtil.cpp
        src/afire/scene/submit/SceneSpatialCull.cpp
        src/afire/scene/submit/SceneSpriteTileCull.cpp
        src/afire/scene/texture/SceneTileAtlas.cpp
        src/afire/scene/submit/Scene2DSubmitCaps.cpp
        src/afire/scene/submit/SceneTilemapSubmit.cpp
        src/afire/scene/submit/RenderLayerRegistry.cpp
        src/afire/scene/submit/DrawableSortResolver.cpp
        src/afire/scene/mesh/Mesh.cpp
        src/afire/scene/mesh/MeshRaycast.cpp
        src/afire/scene/query/SceneRaycast.cpp
        src/afire/scene/query/ScenePhysicsRaycast3D.cpp
        src/afire/scene/query/SceneQuery3D.cpp
        src/afire/scene/mesh/TerrainMeshGenerator.cpp
        src/afire/scene/mesh/mesh_gltf.cpp
        src/afire/scene/assets/gltf/GltfContentClassifier.cpp
        src/afire/scene/assets/gltf/GltfMeshBuilder.cpp
        src/afire/scene/assets/gltf/GltfUncompressedPrimitiveDecoder.cpp
        src/afire/scene/assets/gltf/GltfDracoPrimitiveDecoder.cpp
        src/afire/scene/assets/gltf/GltfPrimitiveDecoderRegistry.cpp
        src/afire/scene/assets/gltf/GltfMeshoptBuffers.cpp
        src/afire/scene/assets/gltf/GltfDataLoader.cpp
        src/afire/scene/assets/gltf/GltfSkinnedMeshBuilder.cpp
        src/afire/scene/assets/gltf/GltfAnimationEvents.cpp
        src/afire/scene/assets/gltf/GltfSkinNodeLoader.cpp
        src/afire/scene/assets/gltf/GltfSkinnedLoadValidator.cpp
        src/afire/scene/assets/gltf/GltfNodeTransforms.cpp
        src/afire/scene/assets/gltf/GltfRigidLoader.cpp
        src/afire/scene/assets/gltf/GltfSceneLoader.cpp
        src/afire/scene/assets/gltf/GltfSceneImporter.cpp
        src/afire/scene/assets/gltf/GltfAssetBindings.cpp
        src/afire/scene/assets/gltf/SkinnedGltfMaterialPresenter.cpp
        src/afire/scene/material/GltfMaterial.cpp
        src/afire/scene/material/MaterialAsset.cpp
        src/afire/scene/material/MaterialLibraryBinding.cpp
        src/afire/scene/material/MaterialAssetLoader.cpp
        src/afire/scene/texture/SceneTextureAtlas.cpp
        src/afire/scene/mesh/SkinnedMesh.cpp
        src/afire/scene/mesh/skinned_mesh_gltf.cpp
        src/afire/scene/assets/gltf/cgltf_impl.cpp
        src/afire/scene/texture/Texture2D.cpp
        src/afire/scene/texture/TextureMipLevel.cpp
        src/afire/scene/texture/TextureFormat.cpp
        src/afire/scene/texture/TextureMipChain.cpp
        src/afire/scene/texture/TextureBlockCompressor.cpp
        src/afire/scene/texture/TextureLoader.cpp
        src/afire/scene/texture/StbImageTextureLoader.cpp
        src/afire/scene/texture/StbHdrFloatTextureLoader.cpp
        src/afire/scene/texture/TextureHalfFloat.cpp
        src/afire/scene/texture/Ktx2TextureLoader.cpp
        src/afire/scene/texture/stb_image_impl.cpp
        src/afire/ui/text/Font.cpp
        src/afire/ecs/components/rendering/TextOverlayComponent.cpp
        src/afire/ecs/components/ui/UiCanvasComponent.cpp
        src/afire/ecs/components/rendering/SkyComponent.cpp
        src/afire/ecs/components/rendering/BillboardComponent.cpp
        src/afire/ecs/components/rendering/ParticleEmitterComponent.cpp
        src/afire/scene/vfx/VfxLibrary.cpp
        src/afire/scene/vfx/ParticleCurves.cpp
        src/afire/scene/vfx/modules/ParticleModuleRegistry.cpp
        src/afire/scene/vfx/VfxEmitterParams.cpp
        src/afire/scene/vfx/VfxEffectDefinition.cpp
        src/afire/scene/vfx/VfxAsset.cpp
        src/afire/scene/vfx/VfxAssetLoader.cpp
        src/afire/scene/vfx/VfxSubsystem.cpp
        src/afire/ecs/components/rendering/VfxPlayerComponent.cpp
        src/afire/ecs/components/rendering/TerrainComponent.cpp
        src/afire/ecs/components/water/WaterBodyComponent.cpp
        src/afire/scene/water/WaterBodyExtent.cpp
        src/afire/scene/water/WaterSurfaceMesh.cpp
        src/afire/scene/water/WaterWaveSettings.cpp
        src/afire/scene/water/GerstnerWave.cpp
        src/afire/scene/water/GerstnerWaveSurface.cpp
        src/afire/scene/water/WaterWavePreset.cpp
        src/afire/scene/water/WaterPresetAssetLoader.cpp
        src/afire/scene/water/WaterRenderingProfile.cpp
        src/afire/scene/water/WaterWaveDirection.cpp
        src/afire/ui/core/UiElementBase.cpp
        src/afire/ui/core/UiTheme.cpp
        src/afire/ui/core/UiThemeCatalog.cpp
        src/afire/ui/core/UiLayoutMetrics.cpp
        src/afire/ui/core/UiPaintContext.cpp
        src/afire/ui/core/UiSpriteSlice.cpp
        src/afire/ui/core/AfireUiRenderer.cpp
        src/afire/ui/core/ImguiUiRenderer.cpp
        src/afire/ui/core/UiStateStore.cpp
        src/afire/ui/core/UiPointerState.cpp
        src/afire/ui/core/UiInputRouter.cpp
        src/afire/ui/afire/controls/AfireControls.cpp
        src/afire/ui/afire/controls/AfireTextBox.cpp
        src/afire/ui/afire/controls/AfireList.cpp
        src/afire/ui/afire/controls/AfireMultiSelectList.cpp
        src/afire/ui/afire/controls/AfireScrollPanel.cpp
        src/afire/ui/afire/controls/AfireTreeView.cpp
        src/afire/ui/afire/AfireUiControlsFactory.cpp
        src/afire/ui/imgui/controls/ImguiControls.cpp
        src/afire/ui/imgui/controls/ImguiListControls.cpp
        src/afire/ui/imgui/DearImguiControlsFactory.cpp
        src/afire/ui/runtime/AfireUiBackend.cpp
        src/afire/ui/runtime/DearImguiUiBackend.cpp
        src/afire/ui/runtime/EditorLayoutStore.cpp
        src/afire/ui/runtime/UiContextMenu.cpp
        src/afire/ui/runtime/UiScene.cpp
        src/afire/ui/runtime/UiSystem.cpp
        src/afire/ui/runtime/UiToolkitSettings.cpp
        src/afire/ui/imgui/ImGuiLayerRegistry.cpp
        src/afire/ui/imgui/ImGuiLayerFactory.cpp
        src/afire/render/platform/window.cpp
        src/afire/render/core/VulkanDeviceContext.cpp
        src/afire/render/core/VulkanFrameCapture.cpp
        src/afire/render/core/VulkanFrameSync.cpp
        src/afire/render/scene/VulkanSceneDescriptors.cpp
        src/afire/render/scene/VulkanIblBrdfLut.cpp
        src/afire/render/present/VulkanSceneDepthCopy.cpp
        src/afire/render/scene/VulkanSceneOpaqueBackground.cpp
        src/afire/render/scene/VulkanSceneOpaqueSnapshot.cpp
        src/afire/render/scene/VulkanWaterPass.cpp
        src/afire/render/scene/WaterPushConstantsBuilder.cpp
        src/afire/render/scene/VulkanOffscreenRenderTarget.cpp
        src/afire/render/scene/VulkanRenderTargetRegistry.cpp
        src/afire/scene/render/RenderTexture.cpp
        src/afire/render/core/VulkanRenderer.cpp
        src/afire/render/shadow/VulkanDirectionalShadowCascadeMath.cpp
        src/afire/render/shadow/VulkanDirectionalShadowPass.cpp
        src/afire/render/shadow/VulkanPunctualShadowPass.cpp
        src/afire/render/shadow/VulkanShadowCastDraw.cpp
        src/afire/render/post/VulkanHdrTonemapPass.cpp
        src/afire/render/post/VulkanScreenSpaceEffectsPass.cpp
        src/afire/render/sprites2d/VulkanParticlePass.cpp
        src/afire/render/gpu/VulkanBlendAttachment.cpp
        src/afire/render/sprites2d/VulkanSpritePass.cpp
        src/afire/render/sprites2d/Scene2DComposite.cpp
        src/afire/render/sprites2d/Scene2DMinimap.cpp
        src/afire/ecs/components/rendering/Scene2DCompositeViewComponent.cpp
        src/afire/scene/spawn/GameObjectPool.cpp
        src/afire/render/sprites2d/VulkanTilemapPass.cpp
        src/afire/render/foliage/VulkanFoliageInstancedPass.cpp
        src/afire/render/sprites2d/Vulkan2DCompositePass.cpp
        src/afire/render/sprites2d/VulkanCompositeTonemapBlit.cpp
        src/afire/render/sprites2d/VulkanScene2DCompositeCapture.cpp
        src/afire/render/scene/VulkanSceneMeshDraw.cpp
        src/afire/render/scene/SceneSkinSsboBatch.cpp
        src/afire/render/scene/VulkanDecalPass.cpp
        src/afire/render/scene/VulkanSceneOpaquePass.cpp
        src/afire/render/scene/VulkanScenePipeline.cpp
        src/afire/render/scene/VulkanSceneTextureUploader.cpp
        src/afire/render/scene/VulkanSceneHdrTextureUploader.cpp
        src/afire/render/scene/VulkanCustomMeshPool.cpp
        src/afire/render/scene/VulkanDeferredUploadBatch.cpp
        src/afire/render/scene/VulkanSceneUniformWriter.cpp
        src/afire/render/scene/VulkanClusteredForwardLights.cpp
        src/afire/render/capture/VulkanScreenshotCapture.cpp
        src/afire/render/capture/VulkanVideoCapture.cpp
        src/afire/render/capture/FrameCaptureWatermark.cpp
        src/afire/media/VideoRecorder.cpp
        src/afire/render/gpu/VulkanSpvShaderLoader.cpp
        src/afire/render/ui/VulkanScreenUiClip.cpp
        src/afire/render/ui/VulkanScreenUiPass.cpp
        src/afire/render/gpu/VulkanGpuInstance.cpp
        src/afire/render/gpu/VulkanGpuPhysicalDevice.cpp
        src/afire/render/gpu/VulkanGpuSwapchain.cpp
        src/afire/render/gpu/VulkanGpuBufferImage.cpp
        src/afire/render/gpu/SceneTextureArrayFormat.cpp
        src/afire/render/gpu/VulkanGpuMeshInterleaved.cpp
        src/afire/render/gpu/VulkanSkinnedMeshCpuPack.cpp
        src/afire/render/present/VulkanPresentRenderPass.cpp
        src/afire/render/lighting/SceneLightingProfile.cpp
        src/afire/render/lighting/SceneLightingResolver.cpp
        src/afire/render/lighting/SceneLightingSetup.cpp
        src/afire/render/lighting/SceneShadowParticipation.cpp
        src/afire/engine/SceneRenderParams.cpp
        src/afire/render/present/VulkanDepthResources.cpp
        src/afire/render/present/VulkanPresentationSwapchain.cpp
        src/afire/render/present/VulkanPresentationFramebuffers.cpp
        src/afire/scene/volume/RenderVolumes.cpp
        src/afire/scene/volume/VolumeRegions.cpp
        src/afire/scene/submit/LitScene.cpp
        src/afire/scene/submit/LitSceneSubmitter.cpp
        src/afire/scene/submit/SceneDrawListSorter.cpp
        src/afire/scene/submit/SceneSkinnedDrawPalette.cpp
        src/afire/scene/submit/MeshInstancedSceneCollector.cpp
        src/afire/scene/submit/SceneMeshInstancedShadowCast.cpp
        src/afire/scene/lod/MeshLodSelector.cpp
        src/afire/scene/lod/MeshLodSubmit.cpp
        src/afire/scene/submit/SceneMeshSubmitCollectors.cpp
        src/afire/scene/submit/SceneRigidMeshDrawBuilder.cpp
        src/afire/scene/submit/SceneSubmit.cpp
        src/afire/scene/submit/SkinnedAnimationBudget.cpp
        src/afire/scene/submit/SkinnedPaletteResolver.cpp
        src/afire/scene/submit/SkinnedAnimationService.cpp
        src/afire/scene/submit/SkinnedIkService.cpp
        src/afire/animation/ik/TwoBoneIkSolver.cpp
        src/afire/animation/ik/FootIkLimbSolver.cpp
        src/afire/animation/ik/SpineAimIkSolver.cpp
        src/afire/animation/ik/IkGroundProbe.cpp
        src/afire/animation/ik/SkinnedIkPipeline.cpp
        src/afire/ecs/components/animation/FootIkComponent.cpp
        src/afire/ecs/components/animation/AimIkComponent.cpp
        src/afire/scene/submit/SkinnedSceneDrawMaterialApplicator.cpp
        src/afire/scene/submit/SceneSubmitWater.cpp
        src/afire/scene/submit/SceneSubmitLighting.cpp
        src/afire/scene/submit/SceneSubmitMaterial.cpp
        src/afire/scene/submit/SceneTextureLayerOverflow.cpp
        src/afire/scene/serialization/ComponentSnapshotRegistry.cpp
        src/afire/scene/serialization/MaterialSlotSnapshot.cpp
        src/afire/scene/serialization/GltfInstanceOverrides.cpp
        src/afire/scene/serialization/ComponentSnapshotHandlersExtended.cpp
        src/afire/scene/serialization/ComponentSnapshotHandlersMore.cpp
        src/afire/scene/serialization/ComponentSnapshotHandlersRendering.cpp
        src/afire/scene/serialization/ComponentSnapshotHandlersTilemap.cpp
        src/afire/gameplay/save/GameSave.cpp
        src/afire/gameplay/Combat3D.cpp
        src/afire/gameplay/fps/FpsPlayerLocomotion.cpp
        src/afire/ecs/components/gameplay/HitscanWeapon3DComponent.cpp
        src/afire/ecs/components/gameplay/AmmoGrant3DComponent.cpp
        src/afire/ecs/components/gameplay/DamageZone3DComponent.cpp
        src/afire/ecs/components/gameplay/ShootingTarget3DComponent.cpp
        src/afire/ecs/components/gameplay/Usable3DComponent.cpp
        src/afire/ecs/components/gameplay/WeaponLoadout3DComponent.cpp
        src/afire/ecs/components/gameplay/WeaponPickup3DComponent.cpp
        src/afire/ecs/components/world/CheckpointVolume3DComponent.cpp
        src/afire/ecs/components/world/EnemySpawnPoint3DComponent.cpp
        src/afire/ecs/components/world/ObjectiveMarkerComponent.cpp
        src/afire/ecs/components/physics/3d/Projectile3DComponent.cpp
        src/afire/gameplay/fps/FpsPlayerPawn.cpp
        src/afire/gameplay/fps/FpsCampaignSession.cpp
        src/afire/gameplay/fps/FpsCampaignSave.cpp
        src/afire/gameplay/fps/FpsEncounterDirector.cpp
        src/afire/scene/level/LevelTransitionDirector.cpp
        src/afire/scene/level/LevelTransitionSpec.cpp
        src/afire/scene/level/LevelPortal.cpp
        src/afire/scene/level/LevelMapRuntime.cpp
        src/afire/scene/level/SceneInstanceAssetLedger.cpp
        src/afire/scene/serialization/ComponentSnapshotHandlersPhysics2DExtended.cpp
        src/afire/scene/serialization/ComponentSnapshotHandlersUi.cpp
        src/afire/scene/serialization/ComponentSnapshotHandlersGameplay.cpp
        src/afire/ecs/components/gameplay/DamageableComponent.cpp
        src/afire/scene/serialization/ComponentSnapshotHandlersGameFlow.cpp
        src/afire/ecs/components/gameplay/GameStateComponent.cpp
        src/afire/ecs/components/gameplay/GameFlowTriggerComponent.cpp
        src/afire/scene/serialization/ComponentSnapshotPayload.cpp
        src/afire/scene/serialization/TilemapComponentSnapshot.cpp
        src/afire/scene/serialization/UiWidgetSnapshot.cpp
        src/afire/scene/serialization/SceneSerializer.cpp
        src/afire/scene/assets/GltfAssetPathResolver.cpp
        src/afire/scene/assets/ScenePathResolver.cpp
        src/afire/scene/core/spawn/SceneSpawn.cpp
        src/afire/scene/core/spawn/SceneSpawn2D.cpp
        src/afire/scene/core/load/SceneInstanceTracker.cpp
        src/afire/scene/core/SceneEntityRole.cpp
        src/afire/scene/core/load/SceneLoadSession.cpp
        src/afire/scene/prefab/PrefabCatalog.cpp
        src/afire/scene/prefab/GltfPrefabImporter.cpp
        src/afire/scene/editor/SceneEditorContentModel.cpp
        src/afire/scene/editor/ScenePlacementActions.cpp
        src/afire/scene/editor/SceneEditorPlaySession.cpp
        src/afire/scene/editor/SceneEditorCameraController.cpp
        src/afire/scene/editor/TransformGizmo.cpp
        src/afire/scene/editor/SceneEditorAssetCatalog.cpp
        src/afire/scene/editor/SceneEditorAssetBrowser.cpp
        src/afire/scene/editor/SceneLevelLoader.cpp
        src/afire/scene/editor/GltfImportService.cpp
        src/afire/platform/NativeFilePicker.cpp
        src/afire/scene/prefab/PrefabInstantiator.cpp
        src/afire/scene/prefab/PrefabOverrideMap.cpp
        src/afire/scene/assets/AssetHandle.cpp
        src/afire/scene/assets/streaming/RegionAssetStreamer.cpp
        src/afire/scene/assets/GameWorldAssetLoader.cpp
        src/afire/scene/core/load/SceneManager.cpp
        src/afire/physics/2d/shapes/BoxShape2D.cpp
        src/afire/physics/2d/BroadPhase2D.cpp
        src/afire/physics/2d/CharacterController2D.cpp
        src/afire/physics/2d/shapes/CircleShape2D.cpp
        src/afire/physics/2d/colliders/Collider2D.cpp
        src/afire/physics/2d/colliders/ColliderBakePipeline2D.cpp
        src/afire/physics/2d/colliders/ColliderBakeStrategies2D.cpp
        src/afire/physics/2d/Collision2D.cpp
        src/afire/physics/2d/simulation/ContactResolver2D.cpp
        src/afire/physics/2d/shapes/ConvexPolygonShape2D.cpp
        src/afire/physics/2d/colliders/DynamicBody2D.cpp
        src/afire/physics/2d/colliders/DynamicCollider2D.cpp
        src/afire/physics/2d/simulation/JointSolver2D.cpp
        src/afire/physics/2d/shapes/NarrowPhase2D.cpp
        src/afire/physics/2d/PhysicsMaterial2D.cpp
        src/afire/physics/2d/PhysicsQueries2D.cpp
        src/afire/physics/2d/PhysicsWorld2D.cpp
        src/afire/physics/2d/PolygonCollider2D.cpp
        src/afire/physics/2d/simulation/RigidbodyIntegrator2D.cpp
        src/afire/physics/2d/shapes/ShapeContact2DDetail.cpp
        src/afire/physics/2d/shapes/ShapeFactory2D.cpp
        src/afire/physics/2d/SpatialHashGrid2D.cpp
        src/afire/physics/2d/TilemapCollider2D.cpp
        src/afire/physics/2d/TilemapCollisionBake.cpp
        src/afire/physics/2d/simulation/TriggerDispatcher2D.cpp
        src/afire/physics/2d/TriggerVolume2D.cpp
        src/afire/physics/3d/shapes/BoxShape3D.cpp
        src/afire/physics/3d/BroadPhase3D.cpp
        src/afire/physics/3d/shapes/CapsuleShape3D.cpp
        src/afire/physics/3d/CharacterController3D.cpp
        src/afire/physics/3d/colliders/Collider3D.cpp
        src/afire/physics/3d/colliders/ColliderBakePipeline3D.cpp
        src/afire/physics/3d/colliders/ColliderBakeStrategies3D.cpp
        src/afire/physics/3d/Collision3D.cpp
        src/afire/physics/3d/simulation/CcdObstacle3D.cpp
        src/afire/physics/3d/simulation/CcdObstacleCatalog3D.cpp
        src/afire/physics/3d/simulation/ContactResolver3D.cpp
        src/afire/physics/3d/colliders/DynamicBody3D.cpp
        src/afire/physics/3d/colliders/DynamicCollider3D.cpp
        src/afire/physics/3d/simulation/JointSolver3D.cpp
        src/afire/physics/3d/MeshCollider3D.cpp
        src/afire/physics/3d/shapes/NarrowPhase3D.cpp
        src/afire/physics/3d/PhysicsBodyHandoff3D.cpp
        src/afire/physics/3d/colliders/PhysicsCollider3DFilter.cpp
        src/afire/physics/3d/simulation/PhysicsContactBroadcaster3D.cpp
        src/afire/physics/3d/simulation/PhysicsFixedStepClock.cpp
        src/afire/physics/3d/PhysicsQueries3D.cpp
        src/afire/physics/3d/PhysicsQueryDynamicCatalog3D.cpp
        src/afire/physics/3d/simulation/PhysicsSimulationRecorder3D.cpp
        src/afire/physics/3d/PhysicsWorld3D.cpp
        src/afire/physics/3d/simulation/RigidbodyIntegrator3D.cpp
        src/afire/physics/3d/shapes/ShapeContact3DDetail.cpp
        src/afire/physics/3d/shapes/ShapeFactory3D.cpp
        src/afire/physics/3d/SpatialHashGrid3D.cpp
        src/afire/physics/3d/shapes/SphereShape3D.cpp
        src/afire/physics/3d/simulation/SweptCcd3D.cpp
        src/afire/physics/3d/TriggerVolume3D.cpp
        src/afire/physics/PhysicsJoints.cpp
        src/afire/physics/PhysicsSubsystem.cpp
        src/afire/physics/core/ColliderFilter.cpp
        src/afire/physics/core/ColliderMaterial.cpp
        src/afire/forge/ForgeLexer.cpp
        src/afire/forge/ForgeParser.cpp
        src/afire/forge/ForgeSdf.cpp
        src/afire/forge/ForgeManifold.cpp
        src/afire/forge/ForgeTextureResolver.cpp
        src/afire/forge/ForgeUv.cpp
        src/afire/forge/ForgeEvaluator.cpp
        src/afire/forge/ForgeLang.cpp
        src/afire/forge/GltfBinaryWriter.cpp
        src/afire/forge/ForgeModelingSubsystem.cpp
        src/afire/forge/providers/PassthroughForgeProvider.cpp
        src/afire/forge/providers/HttpCloudForgeProvider.cpp
        src/afire/forge/providers/LocalLlmForgeProvider.cpp
        src/afire/ecs/components/physics/3d/PhysicsContactListener3DComponent.cpp
        src/afire/ecs/components/physics/3d/PhysicsAttachedBody3DComponent.cpp
        src/afire/animation/character/KinematicCharacterMotor.cpp
        src/afire/animation/character/MotionArbitrator.cpp
        src/afire/animation/character/CharacterRootMotionApplicator.cpp
        src/afire/animation/character/CharacterSimulationPipeline.cpp
        src/afire/ecs/components/character/Character3DBodyComponent.cpp
        src/afire/ecs/components/character/Character3DVisualComponent.cpp
        src/afire/animation/AnimationJointMask.cpp
        src/afire/ecs/components/animation/AnimationLayerStackComponent.cpp
        src/afire/ecs/components/physics/3d/Hurtbox3DComponent.cpp
        src/afire/ai/fsm/FiniteStateMachine.cpp
        src/afire/ai/steering/SteeringBehaviors.cpp
        src/afire/ai/steering/SteeringBehaviors2D.cpp
        src/afire/ai/GridNavAgent2DMotion.cpp
        src/afire/ai/steering/SteeringBehaviors3D.cpp
        src/afire/ai/path/GridPathfinder.cpp
        src/afire/ai/goap/GoapPlanner.cpp
        src/afire/ai/fuzzy/FuzzyLogic.cpp
        src/afire/ai/AiSubsystem.cpp
        src/afire/ai/NavigationSubsystem.cpp
        src/afire/ai/PerceptionSubsystem.cpp
        src/afire/ecs/components/ai/AiAgentComponent.cpp
        src/afire/ecs/components/audio/SoundCueComponent.cpp
        src/afire/audio/AmbientAudio.cpp
        src/afire/audio/AudioSpatial.cpp
        src/afire/audio/SoundClip.cpp
        src/afire/audio/ProceduralSoundPresets.cpp
        src/afire/audio/WavDecoder.cpp
        src/afire/audio/SoundMixer.cpp
        src/afire/audio/SoundEngine.cpp
        src/afire/audio/SoundSubsystem.cpp
        src/afire/audio/SoundFileLoader.cpp
        src/afire/audio/DecodeOggStb.cpp
        src/afire/audio/DecodeMp3.cpp
)

if (APPLE)
    list(APPEND AFIRE_ENGINE_SOURCES src/afire/audio/SoundOutputApple.cpp)
    list(APPEND AFIRE_ENGINE_SOURCES src/afire/media/VideoRecorderMac.mm)
    list(APPEND AFIRE_ENGINE_SOURCES src/afire/platform/NativeFilePickerMac.mm)
elseif (WIN32)
    list(APPEND AFIRE_ENGINE_SOURCES src/afire/audio/SoundOutputWin32.cpp)
else ()
    list(APPEND AFIRE_ENGINE_SOURCES src/afire/audio/SoundOutputNull.cpp)
endif ()

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/AfireOptions.cmake)

if (AFIRE_BUILD_ENGINE_DEMOS)
    list(APPEND AFIRE_ENGINE_SOURCES ${AFIRE_ENGINE_DEMO_SOURCES})
endif ()
if (AFIRE_BUILD_EDITOR)
    list(APPEND AFIRE_ENGINE_SOURCES ${AFIRE_ENGINE_EDITOR_SOURCES})
endif ()

if (AFIRE_BUILD_ENGINE_SHARED)
    add_library(AfireEngine SHARED ${AFIRE_ENGINE_SOURCES})
    if (WIN32)
        set_target_properties(AfireEngine PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
    endif ()
else ()
    add_library(AfireEngine STATIC ${AFIRE_ENGINE_SOURCES})
endif ()
set_target_properties(AfireEngine PROPERTIES POSITION_INDEPENDENT_CODE ON)
if (AFIRE_BUILD_ENGINE_SHARED AND APPLE)
    set_target_properties(AfireEngine PROPERTIES MACOSX_RPATH ON)
endif ()
add_dependencies(AfireEngine AfireShaders)

if (AFIRE_BUILD_EDITOR)
    target_compile_definitions(AfireEngine PUBLIC AFIRE_HAS_EDITOR=1)
else ()
    target_compile_definitions(AfireEngine PUBLIC AFIRE_HAS_EDITOR=0)
endif ()

target_include_directories(AfireEngine PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_BINARY_DIR}/include
        PRIVATE
        ${AFIRE_STB_DIR}
        ${AFIRE_AUDIO_CODEC_DIR}
        ${AFIRE_CGLTF_DIR}
)

if (APPLE)
    target_compile_definitions(AfireEngine PUBLIC AFIRE_PLATFORM_APPLE=1)
endif ()

target_link_libraries(AfireEngine PUBLIC
        glfw
        Vulkan::Vulkan
        manifold
)

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/AfireTextureCompression.cmake)
afire_setup_texture_compression(AfireEngine)

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/AfireGltfDraco.cmake)
afire_setup_gltf_draco(AfireEngine)

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/AfireGltfMeshopt.cmake)
afire_setup_gltf_meshopt(AfireEngine)

if (AFIRE_ENABLE_IMGUI)
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/AfireImGui.cmake)
    afire_setup_imgui(AfireEngine)
else ()
    target_compile_definitions(AfireEngine PUBLIC AFIRE_ENABLE_IMGUI=0)
endif ()

if (APPLE)
    target_link_libraries(AfireEngine PUBLIC
            "-framework AudioToolbox"
            "-framework AVFoundation"
            "-framework CoreMedia"
            "-framework CoreVideo"
            "-framework VideoToolbox"
            "-framework AppKit"
            "-framework UniformTypeIdentifiers")
endif ()

if (WIN32)
    target_link_libraries(AfireEngine PUBLIC ole32 uuid)
endif ()

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/AfireExecutables.cmake)
