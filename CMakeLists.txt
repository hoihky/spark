cmake_minimum_required(VERSION 3.28)
project(Spark LANGUAGES CXX C)

# AppleClang (Xcode) and many CMake versions do not enable C++26 yet; use 23 until they catch up.
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- Dependencies ---
include(FetchContent)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/SparkFetchContent.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/SparkPathPrivacy.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/SparkRuntimeAssets.cmake)
spark_fetchcontent_before_populate()
FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.4
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

# Manifold mesh booleans for SparkForge carve/keep (CSG).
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
set(SPARK_STB_DIR "${CMAKE_BINARY_DIR}/_deps/spark_stb")
set(SPARK_STB_IMAGE_H "${SPARK_STB_DIR}/stb_image.h")
if (NOT EXISTS "${SPARK_STB_IMAGE_H}")
    file(MAKE_DIRECTORY "${SPARK_STB_DIR}")
    message(STATUS "Downloading stb_image.h")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/nothings/stb/master/stb_image.h"
            "${SPARK_STB_IMAGE_H}"
            TLS_VERIFY ON
    )
endif ()

set(SPARK_STB_IMAGE_WRITE_H "${SPARK_STB_DIR}/stb_image_write.h")
if (NOT EXISTS "${SPARK_STB_IMAGE_WRITE_H}")
    file(MAKE_DIRECTORY "${SPARK_STB_DIR}")
    message(STATUS "Downloading stb_image_write.h")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/nothings/stb/master/stb_image_write.h"
            "${SPARK_STB_IMAGE_WRITE_H}"
            TLS_VERIFY ON
    )
endif ()

set(SPARK_STB_TRUETYPE_H "${SPARK_STB_DIR}/stb_truetype.h")
if (NOT EXISTS "${SPARK_STB_TRUETYPE_H}")
    message(STATUS "Downloading stb_truetype.h")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/nothings/stb/master/stb_truetype.h"
            "${SPARK_STB_TRUETYPE_H}"
            TLS_VERIFY ON
    )
endif ()

# Single-file decoders for Ogg Vorbis + MP3 (Spark::TryLoadSoundClipFromFile).
set(SPARK_AUDIO_CODEC_DIR "${CMAKE_BINARY_DIR}/_deps/spark_audio_codecs")
# Upstream ships Vorbis as a single .c header-library (the old .h URL 404s).
set(SPARK_STB_VORBIS_C "${SPARK_AUDIO_CODEC_DIR}/stb_vorbis.c")
if (NOT EXISTS "${SPARK_STB_VORBIS_C}")
    file(MAKE_DIRECTORY "${SPARK_AUDIO_CODEC_DIR}")
    message(STATUS "Downloading stb_vorbis.c")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/nothings/stb/master/stb_vorbis.c"
            "${SPARK_STB_VORBIS_C}"
            TLS_VERIFY ON
    )
endif ()
set(SPARK_MINIMP3_H "${SPARK_AUDIO_CODEC_DIR}/minimp3.h")
if (NOT EXISTS "${SPARK_MINIMP3_H}")
    file(MAKE_DIRECTORY "${SPARK_AUDIO_CODEC_DIR}")
    message(STATUS "Downloading minimp3.h")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/lieff/minimp3/master/minimp3.h"
            "${SPARK_MINIMP3_H}"
            TLS_VERIFY ON
    )
endif ()
set(SPARK_MINIMP3_EX_H "${SPARK_AUDIO_CODEC_DIR}/minimp3_ex.h")
if (NOT EXISTS "${SPARK_MINIMP3_EX_H}")
    file(MAKE_DIRECTORY "${SPARK_AUDIO_CODEC_DIR}")
    message(STATUS "Downloading minimp3_ex.h")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/lieff/minimp3/master/minimp3_ex.h"
            "${SPARK_MINIMP3_EX_H}"
            TLS_VERIFY ON
    )
endif ()

# UI font: must be a real TTF (many KB). Failed downloads often leave HTML or empty files.
set(SPARK_UI_FONT_TTF "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/Roboto-Regular.ttf")
set(SPARK_UI_FONT_MIN_BYTES 10000)

function (spark_try_download_roboto out_path)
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

set(SPARK_UI_BOLD_FONT_TTF "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/Roboto-Bold.ttf")

function (spark_try_download_roboto_bold out_path)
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

set(_spark_need_bold_font TRUE)
if (EXISTS "${SPARK_UI_BOLD_FONT_TTF}")
    file(SIZE "${SPARK_UI_BOLD_FONT_TTF}" _spark_bold_sz)
    if (_spark_bold_sz GREATER SPARK_UI_FONT_MIN_BYTES)
        set(_spark_need_bold_font FALSE)
    else ()
        spark_path_for_log("${SPARK_UI_BOLD_FONT_TTF}" _spark_bold_log_path)
        message(WARNING "Existing ${_spark_bold_log_path} is too small (${_spark_bold_sz} bytes); re-fetching …")
        file(REMOVE "${SPARK_UI_BOLD_FONT_TTF}")
    endif ()
endif ()
if (_spark_need_bold_font)
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts")
    spark_try_download_roboto_bold("${SPARK_UI_BOLD_FONT_TTF}")
endif ()
if (NOT EXISTS "${SPARK_UI_BOLD_FONT_TTF}")
    message(STATUS "Spark: Roboto-Bold.ttf not present — UI bold will use faux stroke until the file is added or CMake can download it.")
endif ()

set(_spark_need_font TRUE)
if (EXISTS "${SPARK_UI_FONT_TTF}")
    file(SIZE "${SPARK_UI_FONT_TTF}" _spark_font_sz)
    if (_spark_font_sz GREATER SPARK_UI_FONT_MIN_BYTES)
        set(_spark_need_font FALSE)
    else ()
        spark_path_for_log("${SPARK_UI_FONT_TTF}" _spark_font_log_path)
        message(WARNING "Existing ${_spark_font_log_path} is too small (${_spark_font_sz} bytes); re-fetching …")
        file(REMOVE "${SPARK_UI_FONT_TTF}")
    endif ()
endif ()
if (_spark_need_font)
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts")
    spark_try_download_roboto("${SPARK_UI_FONT_TTF}")
endif ()
if (NOT EXISTS "${SPARK_UI_FONT_TTF}")
    message(WARNING "Spark: Roboto-Regular.ttf is missing — UI overlay text will be disabled. "
            "Add a valid TTF to assets/fonts/ or fix network/TLS and re-run CMake.")
endif ()

# Mirror assets into the build tree so SparkDemo finds fonts when the working directory is the build folder.
set(SPARK_BUILD_ASSETS_DIR "${CMAKE_CURRENT_BINARY_DIR}/spark_runtime_assets")
file(MAKE_DIRECTORY "${SPARK_BUILD_ASSETS_DIR}/fonts")
file(MAKE_DIRECTORY "${SPARK_BUILD_ASSETS_DIR}/materials")
file(MAKE_DIRECTORY "${SPARK_BUILD_ASSETS_DIR}/screenshots")
file(MAKE_DIRECTORY "${SPARK_BUILD_ASSETS_DIR}/recordings")
spark_mirror_path_if_changed(
        "${SPARK_UI_FONT_TTF}" "${SPARK_BUILD_ASSETS_DIR}/fonts/Roboto-Regular.ttf" "fonts/Roboto-Regular.ttf")
spark_mirror_path_if_changed(
        "${SPARK_UI_BOLD_FONT_TTF}" "${SPARK_BUILD_ASSETS_DIR}/fonts/Roboto-Bold.ttf" "fonts/Roboto-Bold.ttf")
# Prefer the copied file for the baked-in path when it exists (same bytes as source).
set(SPARK_UI_FONT_PATH "${SPARK_BUILD_ASSETS_DIR}/fonts/Roboto-Regular.ttf")
if (NOT EXISTS "${SPARK_UI_FONT_PATH}")
    set(SPARK_UI_FONT_PATH "${SPARK_UI_FONT_TTF}")
endif ()
set(SPARK_UI_BOLD_FONT_PATH "${SPARK_BUILD_ASSETS_DIR}/fonts/Roboto-Bold.ttf")
if (NOT EXISTS "${SPARK_UI_BOLD_FONT_PATH}")
    set(SPARK_UI_BOLD_FONT_PATH "${SPARK_UI_BOLD_FONT_TTF}")
endif ()

# Equirectangular sky HDRI for Sky demo (Poly Haven CC0; stb loads .hdr as LDR; mirrored into build assets).
set(SPARK_SKY_TEX_NAME "equirect_sky_1k.hdr")
set(SPARK_SKY_TEX_SRC "${CMAKE_CURRENT_SOURCE_DIR}/assets/textures/sky/${SPARK_SKY_TEX_NAME}")
if (NOT EXISTS "${SPARK_SKY_TEX_SRC}")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/textures/sky")
    message(STATUS "Downloading Poly Haven 1k equirect HDR for sky demo")
    file(DOWNLOAD
            "https://dl.polyhaven.org/file/ph-assets/HDRIs/hdr/1k/kloofendal_43d_clear_1k.hdr"
            "${SPARK_SKY_TEX_SRC}"
            TLS_VERIFY ON
    )
endif ()
file(MAKE_DIRECTORY "${SPARK_BUILD_ASSETS_DIR}/textures/sky")
spark_mirror_path_if_changed(
        "${SPARK_SKY_TEX_SRC}" "${SPARK_BUILD_ASSETS_DIR}/textures/sky/${SPARK_SKY_TEX_NAME}" "textures/sky/${SPARK_SKY_TEX_NAME}")
set(SPARK_SKY_TEXTURE_PATH "${SPARK_BUILD_ASSETS_DIR}/textures/sky/${SPARK_SKY_TEX_NAME}")
if (NOT EXISTS "${SPARK_SKY_TEXTURE_PATH}")
    set(SPARK_SKY_TEXTURE_PATH "${SPARK_SKY_TEX_SRC}")
endif ()

# Outdoor sunset HDRI for glTF PBR showcase (Poly Haven CC0; float .hdr via StbHdrFloatTextureLoader).
set(SPARK_STUDIO_HDR_NAME "venice_sunset_1k.hdr")
set(SPARK_STUDIO_HDR_SRC "${CMAKE_CURRENT_SOURCE_DIR}/assets/textures/sky/${SPARK_STUDIO_HDR_NAME}")
if (NOT EXISTS "${SPARK_STUDIO_HDR_SRC}")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/textures/sky")
    message(STATUS "Downloading Poly Haven Venice sunset HDR for glTF samples demo")
    file(DOWNLOAD
            "https://dl.polyhaven.org/file/ph-assets/HDRIs/hdr/1k/venice_sunset_1k.hdr"
            "${SPARK_STUDIO_HDR_SRC}"
            TLS_VERIFY ON
    )
endif ()
spark_mirror_path_if_changed(
        "${SPARK_STUDIO_HDR_SRC}" "${SPARK_BUILD_ASSETS_DIR}/textures/sky/${SPARK_STUDIO_HDR_NAME}"
        "textures/sky/${SPARK_STUDIO_HDR_NAME}")
set(SPARK_STUDIO_HDR_PATH "${SPARK_BUILD_ASSETS_DIR}/textures/sky/${SPARK_STUDIO_HDR_NAME}")
if (NOT EXISTS "${SPARK_STUDIO_HDR_PATH}")
    set(SPARK_STUDIO_HDR_PATH "${SPARK_STUDIO_HDR_SRC}")
endif ()

set(SPARK_CGLTF_DIR "${CMAKE_BINARY_DIR}/_deps/spark_cgltf")
set(SPARK_CGLTF_H "${SPARK_CGLTF_DIR}/cgltf.h")
if (NOT EXISTS "${SPARK_CGLTF_H}")
    file(MAKE_DIRECTORY "${SPARK_CGLTF_DIR}")
    message(STATUS "Downloading cgltf.h")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/jkuhlmann/cgltf/master/cgltf.h"
            "${SPARK_CGLTF_H}"
            TLS_VERIFY ON
    )
endif ()

# Khronos "Damaged Helmet" (glTF-Sample-Assets), glTF-Binary — widely used PBR test model.
set(SPARK_DAMAGED_HELMET_GLB "${CMAKE_CURRENT_SOURCE_DIR}/assets/models/DamagedHelmet.glb")
if (NOT EXISTS "${SPARK_DAMAGED_HELMET_GLB}")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/models")
    message(STATUS "Downloading Khronos glTF-Sample-Assets DamagedHelmet.glb")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/DamagedHelmet/glTF-Binary/DamagedHelmet.glb"
            "${SPARK_DAMAGED_HELMET_GLB}"
            TLS_VERIFY ON
    )
endif ()

# Khronos "Sheen Chair" (KHR_materials_sheen sample; we render base color + lit shading only).
set(SPARK_SHEEN_CHAIR_GLB "${CMAKE_CURRENT_SOURCE_DIR}/assets/models/SheenChair.glb")
if (NOT EXISTS "${SPARK_SHEEN_CHAIR_GLB}")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/models")
    message(STATUS "Downloading Khronos glTF-Sample-Assets SheenChair.glb")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/SheenChair/glTF-Binary/SheenChair.glb"
            "${SPARK_SHEEN_CHAIR_GLB}"
            TLS_VERIFY ON
    )
endif ()

# Khronos Fox — skinned mesh with Walk / Run / Survey animations (ThreeDDemo uses Walk).
set(SPARK_FOX_GLB "${CMAKE_CURRENT_SOURCE_DIR}/assets/models/Fox.glb")
if (NOT EXISTS "${SPARK_FOX_GLB}")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/models")
    message(STATUS "Downloading Khronos glTF-Sample-Models Fox.glb")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Models/main/2.0/Fox/glTF-Binary/Fox.glb"
            "${SPARK_FOX_GLB}"
            TLS_VERIFY ON
    )
endif ()

# Khronos CesiumMan — skinned walking robot (CharacterCamera demo; glTF-Sample-Assets).
set(SPARK_CESIUM_MAN_GLB "${CMAKE_CURRENT_SOURCE_DIR}/assets/models/CesiumMan.glb")
if (NOT EXISTS "${SPARK_CESIUM_MAN_GLB}")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/models")
    message(STATUS "Downloading Khronos glTF-Sample-Assets CesiumMan.glb")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/CesiumMan/glTF-Binary/CesiumMan.glb"
            "${SPARK_CESIUM_MAN_GLB}"
            TLS_VERIFY ON
    )
endif ()

# Khronos Car Concept — PBR concept car (Time of Day demo; glTF-Sample-Assets).
set(SPARK_CAR_CONCEPT_GLB "${CMAKE_CURRENT_SOURCE_DIR}/assets/models/CarConcept.glb")
set(SPARK_CAR_CONCEPT_GLB_MIN_BYTES 11000000)
set(_spark_car_concept_needs_download FALSE)
if (NOT EXISTS "${SPARK_CAR_CONCEPT_GLB}")
    set(_spark_car_concept_needs_download TRUE)
else ()
    file(SIZE "${SPARK_CAR_CONCEPT_GLB}" _spark_car_concept_glb_bytes)
    if (_spark_car_concept_glb_bytes LESS SPARK_CAR_CONCEPT_GLB_MIN_BYTES)
        message(WARNING "CarConcept.glb appears truncated (${_spark_car_concept_glb_bytes} bytes); re-downloading")
        file(REMOVE "${SPARK_CAR_CONCEPT_GLB}")
        set(_spark_car_concept_needs_download TRUE)
    endif ()
endif ()
if (_spark_car_concept_needs_download)
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/models")
    message(STATUS "Downloading Khronos glTF-Sample-Assets CarConcept.glb")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/CarConcept/glTF-Binary/CarConcept.glb"
            "${SPARK_CAR_CONCEPT_GLB}"
            TLS_VERIFY ON
    )
endif ()
unset(_spark_car_concept_needs_download)
unset(_spark_car_concept_glb_bytes)

# Khronos Avocado (Draco) — KHR_draco_mesh_compression display test asset.
set(SPARK_AVOCADO_DRACO_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets/models/AvocadoDraco")
set(SPARK_AVOCADO_DRACO_GLTF "${SPARK_AVOCADO_DRACO_DIR}/Avocado.gltf")
if (NOT EXISTS "${SPARK_AVOCADO_DRACO_GLTF}")
    file(MAKE_DIRECTORY "${SPARK_AVOCADO_DRACO_DIR}")
    message(STATUS "Downloading Khronos glTF-Sample-Assets Avocado (Draco)")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/Avocado/glTF-Draco/Avocado.gltf"
            "${SPARK_AVOCADO_DRACO_GLTF}"
            TLS_VERIFY ON
    )
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/Avocado/glTF-Draco/Avocado.bin"
            "${SPARK_AVOCADO_DRACO_DIR}/Avocado.bin"
            TLS_VERIFY ON
    )
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/Avocado/glTF-Draco/Avocado_baseColor.png"
            "${SPARK_AVOCADO_DRACO_DIR}/Avocado_baseColor.png"
            TLS_VERIFY ON
    )
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/Avocado/glTF-Draco/Avocado_roughnessMetallic.png"
            "${SPARK_AVOCADO_DRACO_DIR}/Avocado_roughnessMetallic.png"
            TLS_VERIFY ON
    )
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/Avocado/glTF-Draco/Avocado_normal.png"
            "${SPARK_AVOCADO_DRACO_DIR}/Avocado_normal.png"
            TLS_VERIFY ON
    )
endif ()

# Khronos MeshoptCubeTest — EXT/KHR_meshopt_compression display test asset.
set(SPARK_MESHOPT_CUBE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets/models/MeshoptCubeTest")
set(SPARK_MESHOPT_CUBE_GLTF "${SPARK_MESHOPT_CUBE_DIR}/MeshoptCubeTest.gltf")
if (NOT EXISTS "${SPARK_MESHOPT_CUBE_GLTF}")
    file(MAKE_DIRECTORY "${SPARK_MESHOPT_CUBE_DIR}")
    message(STATUS "Downloading Khronos glTF-Sample-Assets MeshoptCubeTest")
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/MeshoptCubeTest/glTF/MeshoptCubeTest.gltf"
            "${SPARK_MESHOPT_CUBE_GLTF}"
            TLS_VERIFY ON
    )
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/MeshoptCubeTest/glTF/MeshoptCubeTest.bin"
            "${SPARK_MESHOPT_CUBE_DIR}/MeshoptCubeTest.bin"
            TLS_VERIFY ON
    )
    file(DOWNLOAD
            "https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/MeshoptCubeTest/glTF/MeshoptCubeTestFallback.bin"
            "${SPARK_MESHOPT_CUBE_DIR}/MeshoptCubeTestFallback.bin"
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

add_custom_target(SparkShaders DEPENDS ${SPV_FILES})

set(SPARK_ASSETS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets")
file(MAKE_DIRECTORY "${SPARK_ASSETS_DIR}/audio")
file(MAKE_DIRECTORY "${SPARK_BUILD_ASSETS_DIR}/audio")
set(SPARK_MAZE_WAV_SRC "${SPARK_ASSETS_DIR}/audio/maze.wav")
if (EXISTS "${SPARK_MAZE_WAV_SRC}")
    file(COPY "${SPARK_MAZE_WAV_SRC}" DESTINATION "${SPARK_BUILD_ASSETS_DIR}/audio")
endif ()
file(MAKE_DIRECTORY "${SPARK_ASSETS_DIR}/textures/terrain")
file(MAKE_DIRECTORY "${SPARK_BUILD_ASSETS_DIR}/textures/terrain")
# Terrain albedo: prefer committed terrain/*.png; seed from Kenney retro tiles when absent.
set(SPARK_TERRAIN_SOIL_SRC "${SPARK_ASSETS_DIR}/textures/terrain/soil_albedo.png")
if (NOT EXISTS "${SPARK_TERRAIN_SOIL_SRC}")
    set(_spark_terrain_soil_seed "${SPARK_ASSETS_DIR}/textures/floor_ground_dirt.png")
    if (EXISTS "${_spark_terrain_soil_seed}")
        file(COPY "${_spark_terrain_soil_seed}" DESTINATION "${SPARK_ASSETS_DIR}/textures/terrain")
        file(RENAME "${SPARK_ASSETS_DIR}/textures/terrain/floor_ground_dirt.png" "${SPARK_TERRAIN_SOIL_SRC}")
    endif ()
endif ()
set(SPARK_TERRAIN_ALBEDO_SRC "${SPARK_ASSETS_DIR}/textures/terrain/ground_albedo.png")
if (NOT EXISTS "${SPARK_TERRAIN_ALBEDO_SRC}")
    set(_spark_terrain_ground_seed "${SPARK_ASSETS_DIR}/textures/floor_ground_grass_overlay.png")
    if (EXISTS "${_spark_terrain_ground_seed}")
        file(COPY "${_spark_terrain_ground_seed}" DESTINATION "${SPARK_ASSETS_DIR}/textures/terrain")
        file(RENAME "${SPARK_ASSETS_DIR}/textures/terrain/floor_ground_grass_overlay.png" "${SPARK_TERRAIN_ALBEDO_SRC}")
    endif ()
endif ()
spark_mirror_path_if_changed(
        "${SPARK_TERRAIN_SOIL_SRC}" "${SPARK_BUILD_ASSETS_DIR}/textures/terrain/soil_albedo.png"
        "textures/terrain/soil_albedo.png")
spark_mirror_path_if_changed(
        "${SPARK_TERRAIN_ALBEDO_SRC}" "${SPARK_BUILD_ASSETS_DIR}/textures/terrain/ground_albedo.png"
        "textures/terrain/ground_albedo.png")
# Kenney / demo textures and sprite packs — mirrored beside the binary for runtime path fallbacks.
spark_mirror_path_if_changed("${SPARK_ASSETS_DIR}/textures" "${SPARK_BUILD_ASSETS_DIR}/textures" "textures_tree")
foreach (_spark_sprite_pack IN ITEMS kenney_simplified-platformer-pack kenney_tiny-dungeon kenney)
    set(_spark_sprite_src "${SPARK_ASSETS_DIR}/sprites/${_spark_sprite_pack}")
    spark_mirror_path_if_changed(
            "${_spark_sprite_src}" "${SPARK_BUILD_ASSETS_DIR}/sprites/${_spark_sprite_pack}"
            "sprites/${_spark_sprite_pack}")
endforeach ()

file(MAKE_DIRECTORY "${SPARK_ASSETS_DIR}/scenes")
file(MAKE_DIRECTORY "${SPARK_ASSETS_DIR}/prefabs")
file(MAKE_DIRECTORY "${SPARK_BUILD_ASSETS_DIR}/scenes")
file(MAKE_DIRECTORY "${SPARK_BUILD_ASSETS_DIR}/prefabs")
file(MAKE_DIRECTORY "${SPARK_BUILD_ASSETS_DIR}/vfx")
spark_mirror_tree_contents_if_changed(
        "${SPARK_ASSETS_DIR}/scenes" "${SPARK_BUILD_ASSETS_DIR}/scenes" "scenes_tree")
spark_mirror_path_if_changed(
        "${SPARK_ASSETS_DIR}/project.spark" "${SPARK_BUILD_ASSETS_DIR}/project.spark" "project.spark")
spark_mirror_tree_contents_if_changed(
        "${SPARK_ASSETS_DIR}/prefabs" "${SPARK_BUILD_ASSETS_DIR}/prefabs" "prefabs_tree")
spark_mirror_tree_contents_if_changed(
        "${SPARK_ASSETS_DIR}/vfx" "${SPARK_BUILD_ASSETS_DIR}/vfx" "vfx_tree")
file(MAKE_DIRECTORY "${SPARK_ASSETS_DIR}/water")
spark_mirror_tree_contents_if_changed(
        "${SPARK_ASSETS_DIR}/water" "${SPARK_BUILD_ASSETS_DIR}/water" "water_tree")

# Kenney CC0 — Simplified Platformer character (idle + walk frames), merged horizontally in Platformer2D demo.
set(SPARK_KENNEY_PLATFORMER_DIR "${SPARK_ASSETS_DIR}/sprites/kenney")
file(MAKE_DIRECTORY "${SPARK_KENNEY_PLATFORMER_DIR}")
set(_kenney_chr_base "https://raw.githubusercontent.com/kefik/kenney/master/SimplifiedPlatformer/Characters")
foreach (_kenney_pf IN ITEMS platformChar_idle.png platformChar_walk1.png platformChar_walk2.png)
    set(_kenney_dst "${SPARK_KENNEY_PLATFORMER_DIR}/${_kenney_pf}")
    if (NOT EXISTS "${_kenney_dst}")
        message(STATUS "Downloading Kenney platformer character ${_kenney_pf} …")
        file(DOWNLOAD "${_kenney_chr_base}/${_kenney_pf}" "${_kenney_dst}" TLS_VERIFY ON STATUS _ks)
        list(GET _ks 0 _krc)
        if (NOT _krc EQUAL 0)
            message(WARNING "Kenney download failed for ${_kenney_pf} — Platformer2D will use procedural placeholder.")
        endif ()
    endif ()
endforeach ()
spark_mirror_path_if_changed(
        "${SPARK_KENNEY_PLATFORMER_DIR}" "${SPARK_BUILD_ASSETS_DIR}/sprites/kenney" "sprites/kenney")

option(SPARK_ENABLE_IMGUI "Integrate Dear ImGui (docking branch) for immediate-mode tool UI" ON)

# Machine-local absolute paths expand here only (under CMAKE_BINARY_DIR); never commit the output — see docs/PATHS_AND_PRIVACY.md.
configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/cmake/spark_config.hpp.in
        ${CMAKE_CURRENT_BINARY_DIR}/include/spark/config.hpp
        @ONLY
)

# If the link step fails with undefined AnimatorComponent / SkinnedMeshComponent / Skeleton /
# TryLoadSkinnedCharacterFromGltf, the build tree is stale: re-run CMake (CLion: Reload CMake Project).
# Shell demos ship with SparkDemo; slim editor/game builds omit these (SPARK_BUILD_ENGINE_DEMOS=OFF).
set(SPARK_ENGINE_DEMO_SOURCES
        src/spark/demo/DemoAssetLoad.cpp
        src/spark/demo/DemoFoundation.cpp
        src/spark/demo/DemoCatalog.cpp
        src/spark/demo/DemoHelpHud.cpp
        src/spark/demo/DemoGuiFrame.cpp
        src/spark/demo/SparkShellDemo.cpp
        src/spark/demo/ShellDemoSceneUtil.cpp
        src/spark/demo/ThreeDDemo.cpp
        src/spark/demo/ToonShadingDemo.cpp
        src/spark/demo/MaterialShowcase3DDemo.cpp
        src/spark/demo/MaterialLibraryWorkflow.cpp
        src/spark/demo/TimeOfDayDemo.cpp
        src/spark/demo/SkyDemo.cpp
        src/spark/demo/TerrainDemo.cpp
        src/spark/demo/VfxShowcaseDemo.cpp
        src/spark/demo/VfxShowcase2DDemo.cpp
        src/spark/demo/SparkPixAtlasLoad.cpp
        src/spark/demo/SparkPixShowcase2DDemo.cpp
        src/spark/demo/GameFlow2DProductPathDemo.cpp
        src/spark/demo/FoliageWindDemo.cpp
        src/spark/demo/GrassFieldTerrainDemo.cpp
        src/spark/demo/SkinnedMultiMaterial3DDemo.cpp
        src/spark/demo/CharacterCameraDemo.cpp
        src/spark/demo/BroadPhase2DDemo.cpp
        src/spark/demo/Platformer2DDemo.cpp
        src/spark/demo/platformer2d/Platformer2DBulletPool.cpp
        src/spark/demo/platformer2d/Platformer2DExplosionFx.cpp
        src/spark/demo/platformer2d/Platformer2DHealthHud.cpp
        src/spark/demo/platformer2d/Platformer2DEnemySquad.cpp
        src/spark/demo/platformer2d/Platformer2DPlayerCombat.cpp
        src/spark/demo/platformer2d/Platformer2DLevelPipeline.cpp
        src/spark/demo/platformer2d/Platformer2DSpawnHost.cpp
        src/spark/demo/Connect3Demo.cpp
        src/spark/demo/Tetris2DDemo.cpp
        src/spark/demo/SpaceInvaders2DDemo.cpp
        src/spark/demo/RenderLayers2DDemo.cpp
        src/spark/demo/TilemapShowcase2DDemo.cpp
        src/spark/demo/PhysicsBallThrow3DDemo.cpp
        src/spark/demo/PhysicsShowcase3DDemo.cpp
        src/spark/demo/ForgeShowcase3DDemo.cpp
        src/spark/demo/Maze3DDemo.cpp
        src/spark/demo/SteeringShowcase3DDemo.cpp
        src/spark/demo/SceneEditor3DDemo.cpp
        src/spark/demo/ImGuiShowcaseDemo.cpp
        src/spark/demo/GltfSamples3DDemo.cpp
        src/spark/demo/ModelViewer3DDemo.cpp
        src/spark/demo/WaterLakeDemo.cpp
)

set(SPARK_ENGINE_EDITOR_SOURCES
        src/spark/demo/DemoGuiFrame.cpp
        src/spark/editor/EditorSelection.cpp
        src/spark/editor/EditorProject.cpp
        src/spark/editor/EditorUiFont.cpp
        src/spark/editor/EditorApplication.cpp
        src/spark/editor/EditorDefaultLayout.cpp
        src/spark/editor/EditorViewport.cpp
        src/spark/editor/EditorCommandStack.cpp
        src/spark/editor/commands/SetTransformCommand.cpp
        src/spark/editor/commands/SetPointLightCommand.cpp
        src/spark/editor/commands/SetParticleEmitterCommand.cpp
        src/spark/editor/commands/SetVfxPlayerCommand.cpp
        src/spark/editor/commands/SetMeshAlbedoCommand.cpp
        src/spark/editor/commands/SetMaterialInspectorCommand.cpp
        src/spark/editor/commands/SetLevelPortalCommand.cpp
        src/spark/editor/commands/SetHitscanWeapon3DCommand.cpp
        src/spark/editor/commands/SetGameObjectNameCommand.cpp
        src/spark/editor/commands/CreateGameObjectCommand.cpp
        src/spark/editor/commands/DestroyGameObjectCommand.cpp
        src/spark/editor/commands/DuplicateGameObjectCommand.cpp
        src/spark/editor/commands/SetGameObjectParentCommand.cpp
        src/spark/editor/hierarchy/HierarchySceneSnapshot.cpp
        src/spark/editor/hierarchy/EditorHierarchyActions.cpp
        src/spark/editor/EditorTextureCatalog.cpp
        src/spark/editor/inspector/InspectorMath.cpp
        src/spark/editor/inspector/InspectorUiBuilder.cpp
        src/spark/editor/inspector/InspectorWidgetRegistry.cpp
        src/spark/editor/inspector/widgets/TransformInspectorWidget.cpp
        src/spark/editor/inspector/widgets/MeshInspectorWidget.cpp
        src/spark/editor/inspector/widgets/PointLightInspectorWidget.cpp
        src/spark/editor/inspector/widgets/ParticleEmitterInspectorWidget.cpp
        src/spark/editor/inspector/widgets/VfxPlayerInspectorWidget.cpp
        src/spark/editor/inspector/widgets/MaterialInspectorWidget.cpp
        src/spark/editor/inspector/widgets/LevelPortalInspectorWidget.cpp
        src/spark/editor/inspector/widgets/HitscanWeapon3DInspectorWidget.cpp
        src/spark/editor/panels/HierarchyPanel.cpp
        src/spark/editor/panels/InspectorPanel.cpp
        src/spark/editor/panels/ProjectBrowserPanel.cpp
        src/spark/editor/panels/EditorDockShell.cpp
        src/spark/demo/SparkEditorDemo.cpp
        src/spark/editor/EditorGame.cpp
)

set(SPARK_ENGINE_SOURCES
        src/Engine.cpp
        src/spark/engine/EngineContext.cpp
        src/spark/engine/GlfwInput.cpp
        src/spark/core/SimulationRng.cpp
        src/spark/ecs/GameObject.cpp
        src/spark/ecs/GameObjectQuery.cpp
        src/spark/ecs/components/core/TransformComponent.cpp
        src/spark/ecs/components/rendering/MeshComponent.cpp
        src/spark/ecs/components/rendering/SpriteComponent.cpp
        src/spark/ecs/components/animation/SpriteAnimatorComponent.cpp
        src/spark/ecs/components/animation/Sprite2DCharacterAnimFsmComponent.cpp
        src/spark/ecs/components/animation/Character3DAnimFsmComponent.cpp
        src/spark/ecs/components/rendering/TilemapComponent.cpp
        src/spark/ecs/components/tilemap/TilemapGameplayGridComponent.cpp
        src/spark/ecs/components/tilemap/TilemapTileAnimatorComponent.cpp
        src/spark/ecs/components/tilemap/TilemapAutotileComponent.cpp
        src/spark/ecs/components/tilemap/TilemapObjectLayerComponent.cpp
        src/spark/ecs/components/tilemap/TilemapObjectSpawnComponent.cpp
        src/spark/ecs/components/tilemap/TilemapObjectGizmoComponent.cpp
        src/spark/ecs/components/tilemap/TilemapMapSourceComponent.cpp
        src/spark/scene/tilemap/TilemapObjectQuery.cpp
        src/spark/scene/tilemap/TilemapObjectSpawnRegistry.cpp
        src/spark/scene/tilemap/TilemapFileResolve.cpp
        src/spark/scene/tilemap/TmxImporter.cpp
        src/spark/scene/tilemap/TilemapDocumentApply.cpp
        src/spark/scene/tilemap/KenneyTinyDungeonGameplay.cpp
        src/spark/scene/tilemap/TileGameplayProperties.cpp
        src/spark/scene/tilemap/TilemapGameplayPlacement.cpp
        src/spark/scene/tilemap/TilemapDerivedDataRebake.cpp
        src/spark/scene/tilemap/TilemapDocumentCapture.cpp
        src/spark/scene/tilemap/TilemapDocumentSerializer.cpp
        src/spark/scene/tilemap/TilemapBrush.cpp
        src/spark/scene/tilemap/TilemapEditRevision.cpp
        src/spark/scene/tilemap/TilemapEditSession.cpp
        src/spark/scene/tilemap/TilemapEditValidator.cpp
        src/spark/scene/tilemap/TilemapSparkMapExporter.cpp
        src/spark/scene/tilemap/TilemapPick.cpp
        src/spark/scene/tilemap/Tileset.cpp
        src/spark/scene/tilemap/TilemapLayerSort.cpp
        src/spark/scene/tilemap/TilemapGameplayRules.cpp
        src/spark/scene/tilemap/TilemapGameplayGrid.cpp
        src/spark/scene/tilemap/TilemapGameplayGridBake.cpp
        src/spark/scene/tilemap/TilemapGridCoordinates.cpp
        src/spark/scene/tilemap/TileAnimationResolve.cpp
        src/spark/scene/tilemap/TileAutotileBake.cpp
        src/spark/ecs/components/rendering/MaterialComponent.cpp
        src/spark/ecs/components/rendering/MultiMaterialComponent.cpp
        src/spark/ecs/components/lighting/PointLightComponent.cpp
        src/spark/ecs/components/lighting/PointLight2DComponent.cpp
        src/spark/ecs/components/lighting/DirectionalLightComponent.cpp
        src/spark/ecs/components/lighting/SpotLightComponent.cpp
        src/spark/ecs/components/camera/CameraComponent.cpp
        src/spark/ecs/components/camera/Camera2DComponent.cpp
        src/spark/ecs/components/camera/Camera2DRigComponent.cpp
        src/spark/ecs/components/camera/ScreenShakeComponent.cpp
        src/spark/ecs/components/camera/CameraFollow3DComponent.cpp
        src/spark/ecs/components/camera/SpringArm3DComponent.cpp
        src/spark/ecs/components/rendering/SkinnedMeshComponent.cpp
        src/spark/ecs/components/animation/AnimationEventReceiverComponent.cpp
        src/spark/ecs/components/animation/AnimationEventVfxComponent.cpp
        src/spark/ecs/components/animation/SpriteAnimationEventReceiverComponent.cpp
        src/spark/ecs/components/animation/SpriteAnimationEventVfxComponent.cpp
        src/spark/ecs/components/animation/RootMotionComponent.cpp
        src/spark/ecs/components/animation/AttachmentSocketComponent.cpp
        src/spark/ecs/components/animation/SkeletonDebugDrawComponent.cpp
        src/spark/ecs/components/animation/AnimatorComponent.cpp
        src/spark/ecs/components/physics/CollisionComponent.cpp
        src/spark/ecs/components/ai/NavMeshAgentComponent.cpp
        src/spark/ecs/components/ai/GridNavAgent2DComponent.cpp
        src/spark/ecs/components/ai/GridPathFollower2DComponent.cpp
        src/spark/ecs/components/input/InputActionMapComponent.cpp
        src/spark/ecs/components/input/PlayerInputComponent.cpp
        src/spark/input/InputReplayRingBuffer.cpp
        src/spark/ecs/components/script/ScriptSignalListenerComponent.cpp
        src/spark/input/InputAction.cpp
        src/spark/input/KeyboardInputBindings.cpp
        src/spark/input/GamepadInputBindings.cpp
        src/spark/scene/tilemap/TilemapObjectLayerCatalog.cpp
        src/spark/ecs/components/rendering/ParallaxLayerComponent.cpp
        src/spark/ecs/components/physics/2d/PolygonCollider2DComponent.cpp
        src/spark/ecs/components/physics/2d/TriggerVolume2DComponent.cpp
        src/spark/ecs/components/physics/2d/Hurtbox2DComponent.cpp
        src/spark/ecs/components/physics/2d/Projectile2DComponent.cpp
        src/spark/ecs/components/camera/CameraBounds2DComponent.cpp
        src/spark/ecs/components/physics/3d/TriggerVolume3DComponent.cpp
        src/spark/animation/Skeleton.cpp
        src/spark/animation/SkeletonPaletteCacheKey.cpp
        src/spark/animation/SkeletonPaletteCache.cpp
        src/spark/animation/LocomotionClipSet.cpp
        src/spark/animation/AnimBlend1D.cpp
        src/spark/animation/locomotion/LocomotionPlanarSample.cpp
        src/spark/animation/locomotion/PlanarLocomotionKinematicsProvider.cpp
        src/spark/animation/locomotion/DirectionalLocomotionClipCatalog.cpp
        src/spark/animation/locomotion/SpeedOnlyLocomotionStrategy.cpp
        src/spark/animation/locomotion/CardinalDirectionMixer.cpp
        src/spark/animation/locomotion/DirectionalLocomotionStrategy.cpp
        src/spark/animation/locomotion/TurnInPlaceController.cpp
        src/spark/animation/locomotion/LocomotionPlaybackApplicator.cpp
        src/spark/animation/locomotion/LocomotionController.cpp
        src/spark/animation/combat/CombatActionTimeline.cpp
        src/spark/animation/combat/CombatGraphTransitionPolicy.cpp
        src/spark/animation/combat/CombatGraphRunner.cpp
        src/spark/animation/combat/Character3DCombatGraphDriver.cpp
        src/spark/animation/RootMotionJointResolver.cpp
        src/spark/animation/RootMotionApplicator.cpp
        src/spark/animation/RootMotionSampler.cpp
        src/spark/scene/camera/FlyCamera.cpp
        src/spark/scene/camera/Camera2D.cpp
        src/spark/scene/camera/WorldSpaceScreenProject.cpp
        src/spark/scene/camera/Camera.cpp
        src/spark/scene/camera/CharacterCameraRig.cpp
        # scene/core — world runtime + facets
        src/spark/scene/core/GameWorld.cpp
        src/spark/scene/core/GameWorldEntityGraph.cpp
        src/spark/scene/core/SceneEntityRef.cpp
        src/spark/scene/core/GameWorldAssetStore.cpp
        src/spark/scene/core/GameWorldPresentation.cpp
        src/spark/scene/core/GameWorldFacets.cpp
        src/spark/scene/core/world/WorldAssets.cpp
        src/spark/scene/core/world/WorldQuery.cpp
        src/spark/scene/foliage/WindSettings.cpp
        src/spark/scene/foliage/WindFrameState.cpp
        src/spark/scene/foliage/WindSubsystem.cpp
        src/spark/scene/foliage/GrassBladeMesh.cpp
        src/spark/scene/foliage/GrassFoliageAlbedoTexture.cpp
        src/spark/scene/foliage/FoliageSceneCollector.cpp
        src/spark/scene/foliage/GrassChunkCoordinate.cpp
        src/spark/scene/foliage/GrassFieldBounds.cpp
        src/spark/scene/foliage/GrassTerrainSurfaceProbe.cpp
        src/spark/scene/foliage/GrassChunkNeighborhood.cpp
        src/spark/scene/foliage/GrassChunkScatterBuilder.cpp
        src/spark/scene/foliage/GrassChunkScatterSettings.cpp
        src/spark/scene/foliage/GrassFieldChunkCache.cpp
        src/spark/scene/foliage/GrassFieldChunkDistanceSort.cpp
        src/spark/scene/foliage/GrassFieldStreamingPolicy.cpp
        src/spark/scene/foliage/GrassFieldInstanceDistanceSort.cpp
        src/spark/scene/foliage/GrassChunkFrustumCull.cpp
        src/spark/scene/foliage/GrassInstanceTintGenerator.cpp
        src/spark/ecs/components/foliage/WindEnvironmentComponent.cpp
        src/spark/ecs/components/foliage/FoliageInstancedMeshComponent.cpp
        src/spark/ecs/components/rendering/RigidMeshInstancedBatchComponent.cpp
        src/spark/ecs/components/rendering/MeshLodComponent.cpp
        src/spark/ecs/components/foliage/GrassFieldComponent.cpp
        src/spark/scene/assets/GameWorldAssetCache.cpp
        src/spark/scene/query/SpatialMath.cpp
        src/spark/scene/spatial/BvhTree.cpp
        src/spark/scene/spatial/OctTree.cpp
        src/spark/scene/spatial/QuadTree.cpp
        src/spark/scene/spatial/SpatialBoundsUtil.cpp
        src/spark/scene/submit/SceneSpatialCull.cpp
        src/spark/scene/submit/SceneSpriteTileCull.cpp
        src/spark/scene/texture/SceneTileAtlas.cpp
        src/spark/scene/submit/Scene2DSubmitCaps.cpp
        src/spark/scene/submit/SceneTilemapSubmit.cpp
        src/spark/scene/submit/RenderLayerRegistry.cpp
        src/spark/scene/submit/DrawableSortResolver.cpp
        src/spark/scene/mesh/Mesh.cpp
        src/spark/scene/mesh/MeshRaycast.cpp
        src/spark/scene/query/SceneRaycast.cpp
        src/spark/scene/query/ScenePhysicsRaycast3D.cpp
        src/spark/scene/query/SceneQuery3D.cpp
        src/spark/scene/mesh/TerrainMeshGenerator.cpp
        src/spark/scene/mesh/mesh_gltf.cpp
        src/spark/scene/assets/gltf/GltfContentClassifier.cpp
        src/spark/scene/assets/gltf/GltfMeshBuilder.cpp
        src/spark/scene/assets/gltf/GltfUncompressedPrimitiveDecoder.cpp
        src/spark/scene/assets/gltf/GltfDracoPrimitiveDecoder.cpp
        src/spark/scene/assets/gltf/GltfPrimitiveDecoderRegistry.cpp
        src/spark/scene/assets/gltf/GltfMeshoptBuffers.cpp
        src/spark/scene/assets/gltf/GltfDataLoader.cpp
        src/spark/scene/assets/gltf/GltfSkinnedMeshBuilder.cpp
        src/spark/scene/assets/gltf/GltfAnimationEvents.cpp
        src/spark/scene/assets/gltf/GltfSkinNodeLoader.cpp
        src/spark/scene/assets/gltf/GltfSkinnedLoadValidator.cpp
        src/spark/scene/assets/gltf/GltfNodeTransforms.cpp
        src/spark/scene/assets/gltf/GltfRigidLoader.cpp
        src/spark/scene/assets/gltf/GltfSceneLoader.cpp
        src/spark/scene/assets/gltf/GltfSceneImporter.cpp
        src/spark/scene/assets/gltf/GltfAssetBindings.cpp
        src/spark/scene/assets/gltf/SkinnedGltfMaterialPresenter.cpp
        src/spark/scene/material/GltfMaterial.cpp
        src/spark/scene/material/MaterialAsset.cpp
        src/spark/scene/material/MaterialLibraryBinding.cpp
        src/spark/scene/material/MaterialAssetLoader.cpp
        src/spark/scene/texture/SceneTextureAtlas.cpp
        src/spark/scene/mesh/SkinnedMesh.cpp
        src/spark/scene/mesh/skinned_mesh_gltf.cpp
        src/spark/scene/assets/gltf/cgltf_impl.cpp
        src/spark/scene/texture/Texture2D.cpp
        src/spark/scene/texture/TextureMipLevel.cpp
        src/spark/scene/texture/TextureFormat.cpp
        src/spark/scene/texture/TextureMipChain.cpp
        src/spark/scene/texture/TextureBlockCompressor.cpp
        src/spark/scene/texture/TextureLoader.cpp
        src/spark/scene/texture/StbImageTextureLoader.cpp
        src/spark/scene/texture/StbHdrFloatTextureLoader.cpp
        src/spark/scene/texture/TextureHalfFloat.cpp
        src/spark/scene/texture/Ktx2TextureLoader.cpp
        src/spark/scene/texture/stb_image_impl.cpp
        src/spark/ui/text/Font.cpp
        src/spark/ecs/components/rendering/TextOverlayComponent.cpp
        src/spark/ecs/components/ui/UiCanvasComponent.cpp
        src/spark/ecs/components/rendering/SkyComponent.cpp
        src/spark/ecs/components/rendering/BillboardComponent.cpp
        src/spark/ecs/components/rendering/ParticleEmitterComponent.cpp
        src/spark/scene/vfx/VfxLibrary.cpp
        src/spark/scene/vfx/ParticleCurves.cpp
        src/spark/scene/vfx/modules/ParticleModuleRegistry.cpp
        src/spark/scene/vfx/VfxEmitterParams.cpp
        src/spark/scene/vfx/VfxEffectDefinition.cpp
        src/spark/scene/vfx/VfxAsset.cpp
        src/spark/scene/vfx/VfxAssetLoader.cpp
        src/spark/scene/vfx/VfxSubsystem.cpp
        src/spark/ecs/components/rendering/VfxPlayerComponent.cpp
        src/spark/ecs/components/rendering/TerrainComponent.cpp
        src/spark/ecs/components/water/WaterBodyComponent.cpp
        src/spark/scene/water/WaterBodyExtent.cpp
        src/spark/scene/water/WaterSurfaceMesh.cpp
        src/spark/scene/water/WaterWaveSettings.cpp
        src/spark/scene/water/GerstnerWave.cpp
        src/spark/scene/water/GerstnerWaveSurface.cpp
        src/spark/scene/water/WaterWavePreset.cpp
        src/spark/scene/water/WaterPresetAssetLoader.cpp
        src/spark/scene/water/WaterRenderingProfile.cpp
        src/spark/scene/water/WaterWaveDirection.cpp
        src/spark/ui/core/UiElementBase.cpp
        src/spark/ui/core/UiTheme.cpp
        src/spark/ui/core/UiThemeCatalog.cpp
        src/spark/ui/core/UiLayoutMetrics.cpp
        src/spark/ui/core/UiPaintContext.cpp
        src/spark/ui/core/UiSpriteSlice.cpp
        src/spark/ui/core/SparkUiRenderer.cpp
        src/spark/ui/core/ImguiUiRenderer.cpp
        src/spark/ui/core/UiStateStore.cpp
        src/spark/ui/core/UiPointerState.cpp
        src/spark/ui/core/UiInputRouter.cpp
        src/spark/ui/spark/controls/SparkControls.cpp
        src/spark/ui/spark/controls/SparkTextBox.cpp
        src/spark/ui/spark/controls/SparkList.cpp
        src/spark/ui/spark/controls/SparkMultiSelectList.cpp
        src/spark/ui/spark/controls/SparkScrollPanel.cpp
        src/spark/ui/spark/controls/SparkTreeView.cpp
        src/spark/ui/spark/SparkUiControlsFactory.cpp
        src/spark/ui/imgui/controls/ImguiControls.cpp
        src/spark/ui/imgui/controls/ImguiListControls.cpp
        src/spark/ui/imgui/DearImguiControlsFactory.cpp
        src/spark/ui/runtime/SparkUiBackend.cpp
        src/spark/ui/runtime/DearImguiUiBackend.cpp
        src/spark/ui/runtime/EditorLayoutStore.cpp
        src/spark/ui/runtime/UiContextMenu.cpp
        src/spark/ui/runtime/UiScene.cpp
        src/spark/ui/runtime/UiSystem.cpp
        src/spark/ui/runtime/UiToolkitSettings.cpp
        src/spark/ui/imgui/ImGuiLayerRegistry.cpp
        src/spark/ui/imgui/ImGuiLayerFactory.cpp
        src/spark/render/platform/window.cpp
        src/spark/render/core/VulkanDeviceContext.cpp
        src/spark/render/core/VulkanFrameCapture.cpp
        src/spark/render/core/VulkanFrameSync.cpp
        src/spark/render/scene/VulkanSceneDescriptors.cpp
        src/spark/render/scene/VulkanIblBrdfLut.cpp
        src/spark/render/present/VulkanSceneDepthCopy.cpp
        src/spark/render/scene/VulkanSceneOpaqueBackground.cpp
        src/spark/render/scene/VulkanSceneOpaqueSnapshot.cpp
        src/spark/render/scene/VulkanWaterPass.cpp
        src/spark/render/scene/WaterPushConstantsBuilder.cpp
        src/spark/render/scene/VulkanOffscreenRenderTarget.cpp
        src/spark/render/scene/VulkanRenderTargetRegistry.cpp
        src/spark/scene/render/RenderTexture.cpp
        src/spark/render/core/VulkanRenderer.cpp
        src/spark/render/shadow/VulkanDirectionalShadowCascadeMath.cpp
        src/spark/render/shadow/VulkanDirectionalShadowPass.cpp
        src/spark/render/shadow/VulkanPunctualShadowPass.cpp
        src/spark/render/shadow/VulkanShadowCastDraw.cpp
        src/spark/render/post/VulkanHdrTonemapPass.cpp
        src/spark/render/post/VulkanScreenSpaceEffectsPass.cpp
        src/spark/render/sprites2d/VulkanParticlePass.cpp
        src/spark/render/gpu/VulkanBlendAttachment.cpp
        src/spark/render/sprites2d/VulkanSpritePass.cpp
        src/spark/render/sprites2d/Scene2DComposite.cpp
        src/spark/render/sprites2d/Scene2DMinimap.cpp
        src/spark/ecs/components/rendering/Scene2DCompositeViewComponent.cpp
        src/spark/scene/spawn/GameObjectPool.cpp
        src/spark/render/sprites2d/VulkanTilemapPass.cpp
        src/spark/render/foliage/VulkanFoliageInstancedPass.cpp
        src/spark/render/sprites2d/Vulkan2DCompositePass.cpp
        src/spark/render/sprites2d/VulkanCompositeTonemapBlit.cpp
        src/spark/render/sprites2d/VulkanScene2DCompositeCapture.cpp
        src/spark/render/scene/VulkanSceneMeshDraw.cpp
        src/spark/render/scene/SceneSkinSsboBatch.cpp
        src/spark/render/scene/VulkanDecalPass.cpp
        src/spark/render/scene/VulkanSceneOpaquePass.cpp
        src/spark/render/scene/VulkanScenePipeline.cpp
        src/spark/render/scene/VulkanSceneTextureUploader.cpp
        src/spark/render/scene/VulkanSceneHdrTextureUploader.cpp
        src/spark/render/scene/VulkanCustomMeshPool.cpp
        src/spark/render/scene/VulkanDeferredUploadBatch.cpp
        src/spark/render/scene/VulkanSceneUniformWriter.cpp
        src/spark/render/scene/VulkanClusteredForwardLights.cpp
        src/spark/render/capture/VulkanScreenshotCapture.cpp
        src/spark/render/capture/VulkanVideoCapture.cpp
        src/spark/render/capture/FrameCaptureWatermark.cpp
        src/spark/media/VideoRecorder.cpp
        src/spark/render/gpu/VulkanSpvShaderLoader.cpp
        src/spark/render/ui/VulkanScreenUiClip.cpp
        src/spark/render/ui/VulkanScreenUiPass.cpp
        src/spark/render/gpu/VulkanGpuInstance.cpp
        src/spark/render/gpu/VulkanGpuPhysicalDevice.cpp
        src/spark/render/gpu/VulkanGpuSwapchain.cpp
        src/spark/render/gpu/VulkanGpuBufferImage.cpp
        src/spark/render/gpu/SceneTextureArrayFormat.cpp
        src/spark/render/gpu/VulkanGpuMeshInterleaved.cpp
        src/spark/render/gpu/VulkanSkinnedMeshCpuPack.cpp
        src/spark/render/present/VulkanPresentRenderPass.cpp
        src/spark/render/lighting/SceneLightingProfile.cpp
        src/spark/render/lighting/SceneLightingResolver.cpp
        src/spark/render/lighting/SceneLightingSetup.cpp
        src/spark/render/lighting/SceneShadowParticipation.cpp
        src/spark/engine/SceneRenderParams.cpp
        src/spark/render/present/VulkanDepthResources.cpp
        src/spark/render/present/VulkanPresentationSwapchain.cpp
        src/spark/render/present/VulkanPresentationFramebuffers.cpp
        src/spark/scene/volume/RenderVolumes.cpp
        src/spark/scene/volume/VolumeRegions.cpp
        src/spark/scene/submit/LitScene.cpp
        src/spark/scene/submit/LitSceneSubmitter.cpp
        src/spark/scene/submit/SceneDrawListSorter.cpp
        src/spark/scene/submit/SceneSkinnedDrawPalette.cpp
        src/spark/scene/submit/MeshInstancedSceneCollector.cpp
        src/spark/scene/submit/SceneMeshInstancedShadowCast.cpp
        src/spark/scene/lod/MeshLodSelector.cpp
        src/spark/scene/lod/MeshLodSubmit.cpp
        src/spark/scene/submit/SceneMeshSubmitCollectors.cpp
        src/spark/scene/submit/SceneRigidMeshDrawBuilder.cpp
        src/spark/scene/submit/SceneSubmit.cpp
        src/spark/scene/submit/SkinnedAnimationBudget.cpp
        src/spark/scene/submit/SkinnedPaletteResolver.cpp
        src/spark/scene/submit/SkinnedAnimationService.cpp
        src/spark/scene/submit/SkinnedIkService.cpp
        src/spark/animation/ik/TwoBoneIkSolver.cpp
        src/spark/animation/ik/FootIkLimbSolver.cpp
        src/spark/animation/ik/SpineAimIkSolver.cpp
        src/spark/animation/ik/IkGroundProbe.cpp
        src/spark/animation/ik/SkinnedIkPipeline.cpp
        src/spark/ecs/components/animation/FootIkComponent.cpp
        src/spark/ecs/components/animation/AimIkComponent.cpp
        src/spark/scene/submit/SkinnedSceneDrawMaterialApplicator.cpp
        src/spark/scene/submit/SceneSubmitWater.cpp
        src/spark/scene/submit/SceneSubmitLighting.cpp
        src/spark/scene/submit/SceneSubmitMaterial.cpp
        src/spark/scene/submit/SceneTextureLayerOverflow.cpp
        src/spark/scene/serialization/ComponentSnapshotRegistry.cpp
        src/spark/scene/serialization/MaterialSlotSnapshot.cpp
        src/spark/scene/serialization/GltfInstanceOverrides.cpp
        src/spark/scene/serialization/ComponentSnapshotHandlersExtended.cpp
        src/spark/scene/serialization/ComponentSnapshotHandlersMore.cpp
        src/spark/scene/serialization/ComponentSnapshotHandlersRendering.cpp
        src/spark/scene/serialization/ComponentSnapshotHandlersTilemap.cpp
        src/spark/gameplay/save/GameSave.cpp
        src/spark/gameplay/Combat3D.cpp
        src/spark/gameplay/fps/FpsPlayerLocomotion.cpp
        src/spark/ecs/components/gameplay/HitscanWeapon3DComponent.cpp
        src/spark/ecs/components/gameplay/AmmoGrant3DComponent.cpp
        src/spark/ecs/components/gameplay/DamageZone3DComponent.cpp
        src/spark/ecs/components/gameplay/ShootingTarget3DComponent.cpp
        src/spark/ecs/components/gameplay/Usable3DComponent.cpp
        src/spark/ecs/components/gameplay/WeaponLoadout3DComponent.cpp
        src/spark/ecs/components/gameplay/WeaponPickup3DComponent.cpp
        src/spark/ecs/components/world/CheckpointVolume3DComponent.cpp
        src/spark/ecs/components/world/EnemySpawnPoint3DComponent.cpp
        src/spark/ecs/components/world/ObjectiveMarkerComponent.cpp
        src/spark/ecs/components/physics/3d/Projectile3DComponent.cpp
        src/spark/gameplay/fps/FpsPlayerPawn.cpp
        src/spark/gameplay/fps/FpsCampaignSession.cpp
        src/spark/gameplay/fps/FpsCampaignSave.cpp
        src/spark/gameplay/fps/FpsEncounterDirector.cpp
        src/spark/scene/level/LevelTransitionDirector.cpp
        src/spark/scene/level/LevelTransitionSpec.cpp
        src/spark/scene/level/LevelPortal.cpp
        src/spark/scene/level/LevelMapRuntime.cpp
        src/spark/scene/level/SceneInstanceAssetLedger.cpp
        src/spark/scene/serialization/ComponentSnapshotHandlersPhysics2DExtended.cpp
        src/spark/scene/serialization/ComponentSnapshotHandlersUi.cpp
        src/spark/scene/serialization/ComponentSnapshotHandlersGameplay.cpp
        src/spark/ecs/components/gameplay/DamageableComponent.cpp
        src/spark/scene/serialization/ComponentSnapshotHandlersGameFlow.cpp
        src/spark/ecs/components/gameplay/GameStateComponent.cpp
        src/spark/ecs/components/gameplay/GameFlowTriggerComponent.cpp
        src/spark/scene/serialization/ComponentSnapshotPayload.cpp
        src/spark/scene/serialization/TilemapComponentSnapshot.cpp
        src/spark/scene/serialization/UiWidgetSnapshot.cpp
        src/spark/scene/serialization/SceneSerializer.cpp
        src/spark/scene/assets/GltfAssetPathResolver.cpp
        src/spark/scene/assets/ScenePathResolver.cpp
        src/spark/scene/core/spawn/SceneSpawn.cpp
        src/spark/scene/core/spawn/SceneSpawn2D.cpp
        src/spark/scene/core/load/SceneInstanceTracker.cpp
        src/spark/scene/core/SceneEntityRole.cpp
        src/spark/scene/core/load/SceneLoadSession.cpp
        src/spark/scene/prefab/PrefabCatalog.cpp
        src/spark/scene/prefab/GltfPrefabImporter.cpp
        src/spark/scene/editor/SceneEditorContentModel.cpp
        src/spark/scene/editor/ScenePlacementActions.cpp
        src/spark/scene/editor/SceneEditorPlaySession.cpp
        src/spark/scene/editor/SceneEditorCameraController.cpp
        src/spark/scene/editor/TransformGizmo.cpp
        src/spark/scene/editor/SceneEditorAssetCatalog.cpp
        src/spark/scene/editor/SceneEditorAssetBrowser.cpp
        src/spark/scene/editor/SceneLevelLoader.cpp
        src/spark/scene/editor/GltfImportService.cpp
        src/spark/platform/NativeFilePicker.cpp
        src/spark/scene/prefab/PrefabInstantiator.cpp
        src/spark/scene/prefab/PrefabOverrideMap.cpp
        src/spark/scene/assets/AssetHandle.cpp
        src/spark/scene/assets/streaming/RegionAssetStreamer.cpp
        src/spark/scene/assets/GameWorldAssetLoader.cpp
        src/spark/scene/core/load/SceneManager.cpp
        src/spark/physics/2d/shapes/BoxShape2D.cpp
        src/spark/physics/2d/BroadPhase2D.cpp
        src/spark/physics/2d/CharacterController2D.cpp
        src/spark/physics/2d/shapes/CircleShape2D.cpp
        src/spark/physics/2d/colliders/Collider2D.cpp
        src/spark/physics/2d/colliders/ColliderBakePipeline2D.cpp
        src/spark/physics/2d/colliders/ColliderBakeStrategies2D.cpp
        src/spark/physics/2d/Collision2D.cpp
        src/spark/physics/2d/simulation/ContactResolver2D.cpp
        src/spark/physics/2d/shapes/ConvexPolygonShape2D.cpp
        src/spark/physics/2d/colliders/DynamicBody2D.cpp
        src/spark/physics/2d/colliders/DynamicCollider2D.cpp
        src/spark/physics/2d/simulation/JointSolver2D.cpp
        src/spark/physics/2d/shapes/NarrowPhase2D.cpp
        src/spark/physics/2d/PhysicsMaterial2D.cpp
        src/spark/physics/2d/PhysicsQueries2D.cpp
        src/spark/physics/2d/PhysicsWorld2D.cpp
        src/spark/physics/2d/PolygonCollider2D.cpp
        src/spark/physics/2d/simulation/RigidbodyIntegrator2D.cpp
        src/spark/physics/2d/shapes/ShapeContact2DDetail.cpp
        src/spark/physics/2d/shapes/ShapeFactory2D.cpp
        src/spark/physics/2d/SpatialHashGrid2D.cpp
        src/spark/physics/2d/TilemapCollider2D.cpp
        src/spark/physics/2d/TilemapCollisionBake.cpp
        src/spark/physics/2d/simulation/TriggerDispatcher2D.cpp
        src/spark/physics/2d/TriggerVolume2D.cpp
        src/spark/physics/3d/shapes/BoxShape3D.cpp
        src/spark/physics/3d/BroadPhase3D.cpp
        src/spark/physics/3d/shapes/CapsuleShape3D.cpp
        src/spark/physics/3d/CharacterController3D.cpp
        src/spark/physics/3d/colliders/Collider3D.cpp
        src/spark/physics/3d/colliders/ColliderBakePipeline3D.cpp
        src/spark/physics/3d/colliders/ColliderBakeStrategies3D.cpp
        src/spark/physics/3d/Collision3D.cpp
        src/spark/physics/3d/simulation/CcdObstacle3D.cpp
        src/spark/physics/3d/simulation/CcdObstacleCatalog3D.cpp
        src/spark/physics/3d/simulation/ContactResolver3D.cpp
        src/spark/physics/3d/colliders/DynamicBody3D.cpp
        src/spark/physics/3d/colliders/DynamicCollider3D.cpp
        src/spark/physics/3d/simulation/JointSolver3D.cpp
        src/spark/physics/3d/MeshCollider3D.cpp
        src/spark/physics/3d/shapes/NarrowPhase3D.cpp
        src/spark/physics/3d/PhysicsBodyHandoff3D.cpp
        src/spark/physics/3d/colliders/PhysicsCollider3DFilter.cpp
        src/spark/physics/3d/simulation/PhysicsContactBroadcaster3D.cpp
        src/spark/physics/3d/simulation/PhysicsFixedStepClock.cpp
        src/spark/physics/3d/PhysicsQueries3D.cpp
        src/spark/physics/3d/PhysicsQueryDynamicCatalog3D.cpp
        src/spark/physics/3d/simulation/PhysicsSimulationRecorder3D.cpp
        src/spark/physics/3d/PhysicsWorld3D.cpp
        src/spark/physics/3d/simulation/RigidbodyIntegrator3D.cpp
        src/spark/physics/3d/shapes/ShapeContact3DDetail.cpp
        src/spark/physics/3d/shapes/ShapeFactory3D.cpp
        src/spark/physics/3d/SpatialHashGrid3D.cpp
        src/spark/physics/3d/shapes/SphereShape3D.cpp
        src/spark/physics/3d/simulation/SweptCcd3D.cpp
        src/spark/physics/3d/TriggerVolume3D.cpp
        src/spark/physics/PhysicsJoints.cpp
        src/spark/physics/PhysicsSubsystem.cpp
        src/spark/physics/core/ColliderFilter.cpp
        src/spark/physics/core/ColliderMaterial.cpp
        src/spark/forge/ForgeLexer.cpp
        src/spark/forge/ForgeParser.cpp
        src/spark/forge/ForgeSdf.cpp
        src/spark/forge/ForgeManifold.cpp
        src/spark/forge/ForgeTextureResolver.cpp
        src/spark/forge/ForgeUv.cpp
        src/spark/forge/ForgeEvaluator.cpp
        src/spark/forge/ForgeLang.cpp
        src/spark/forge/GltfBinaryWriter.cpp
        src/spark/forge/ForgeModelingSubsystem.cpp
        src/spark/forge/providers/PassthroughForgeProvider.cpp
        src/spark/forge/providers/HttpCloudForgeProvider.cpp
        src/spark/forge/providers/LocalLlmForgeProvider.cpp
        src/spark/ecs/components/physics/3d/PhysicsContactListener3DComponent.cpp
        src/spark/ecs/components/physics/3d/PhysicsAttachedBody3DComponent.cpp
        src/spark/animation/character/KinematicCharacterMotor.cpp
        src/spark/animation/character/MotionArbitrator.cpp
        src/spark/animation/character/CharacterRootMotionApplicator.cpp
        src/spark/animation/character/CharacterSimulationPipeline.cpp
        src/spark/ecs/components/character/Character3DBodyComponent.cpp
        src/spark/ecs/components/character/Character3DVisualComponent.cpp
        src/spark/animation/AnimationJointMask.cpp
        src/spark/ecs/components/animation/AnimationLayerStackComponent.cpp
        src/spark/ecs/components/physics/3d/Hurtbox3DComponent.cpp
        src/spark/ai/fsm/FiniteStateMachine.cpp
        src/spark/ai/steering/SteeringBehaviors.cpp
        src/spark/ai/steering/SteeringBehaviors2D.cpp
        src/spark/ai/GridNavAgent2DMotion.cpp
        src/spark/ai/steering/SteeringBehaviors3D.cpp
        src/spark/ai/path/GridPathfinder.cpp
        src/spark/ai/goap/GoapPlanner.cpp
        src/spark/ai/fuzzy/FuzzyLogic.cpp
        src/spark/ai/AiSubsystem.cpp
        src/spark/ai/NavigationSubsystem.cpp
        src/spark/ai/PerceptionSubsystem.cpp
        src/spark/ecs/components/ai/AiAgentComponent.cpp
        src/spark/ecs/components/audio/SoundCueComponent.cpp
        src/spark/audio/AmbientAudio.cpp
        src/spark/audio/AudioSpatial.cpp
        src/spark/audio/SoundClip.cpp
        src/spark/audio/ProceduralSoundPresets.cpp
        src/spark/audio/WavDecoder.cpp
        src/spark/audio/SoundMixer.cpp
        src/spark/audio/SoundEngine.cpp
        src/spark/audio/SoundSubsystem.cpp
        src/spark/audio/SoundFileLoader.cpp
        src/spark/audio/DecodeOggStb.cpp
        src/spark/audio/DecodeMp3.cpp
)

if (APPLE)
    list(APPEND SPARK_ENGINE_SOURCES src/spark/audio/SoundOutputApple.cpp)
    list(APPEND SPARK_ENGINE_SOURCES src/spark/media/VideoRecorderMac.mm)
    list(APPEND SPARK_ENGINE_SOURCES src/spark/platform/NativeFilePickerMac.mm)
elseif (WIN32)
    list(APPEND SPARK_ENGINE_SOURCES src/spark/audio/SoundOutputWin32.cpp)
else ()
    list(APPEND SPARK_ENGINE_SOURCES src/spark/audio/SoundOutputNull.cpp)
endif ()

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/SparkOptions.cmake)

if (SPARK_BUILD_ENGINE_DEMOS)
    list(APPEND SPARK_ENGINE_SOURCES ${SPARK_ENGINE_DEMO_SOURCES})
endif ()
if (SPARK_BUILD_EDITOR)
    list(APPEND SPARK_ENGINE_SOURCES ${SPARK_ENGINE_EDITOR_SOURCES})
endif ()

if (SPARK_BUILD_ENGINE_SHARED)
    add_library(SparkEngine SHARED ${SPARK_ENGINE_SOURCES})
    if (WIN32)
        set_target_properties(SparkEngine PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
    endif ()
else ()
    add_library(SparkEngine STATIC ${SPARK_ENGINE_SOURCES})
endif ()
set_target_properties(SparkEngine PROPERTIES POSITION_INDEPENDENT_CODE ON)
if (SPARK_BUILD_ENGINE_SHARED AND APPLE)
    set_target_properties(SparkEngine PROPERTIES MACOSX_RPATH ON)
endif ()
add_dependencies(SparkEngine SparkShaders)

if (SPARK_BUILD_EDITOR)
    target_compile_definitions(SparkEngine PUBLIC SPARK_HAS_EDITOR=1)
else ()
    target_compile_definitions(SparkEngine PUBLIC SPARK_HAS_EDITOR=0)
endif ()

target_include_directories(SparkEngine PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_BINARY_DIR}/include
        PRIVATE
        ${SPARK_STB_DIR}
        ${SPARK_AUDIO_CODEC_DIR}
        ${SPARK_CGLTF_DIR}
)

if (APPLE)
    target_compile_definitions(SparkEngine PUBLIC SPARK_PLATFORM_APPLE=1)
endif ()

target_link_libraries(SparkEngine PUBLIC
        glfw
        Vulkan::Vulkan
        manifold
)

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/SparkTextureCompression.cmake)
spark_setup_texture_compression(SparkEngine)

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/SparkGltfDraco.cmake)
spark_setup_gltf_draco(SparkEngine)

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/SparkGltfMeshopt.cmake)
spark_setup_gltf_meshopt(SparkEngine)

if (SPARK_ENABLE_IMGUI)
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/SparkImGui.cmake)
    spark_setup_imgui(SparkEngine)
else ()
    target_compile_definitions(SparkEngine PUBLIC SPARK_ENABLE_IMGUI=0)
endif ()

if (APPLE)
    target_link_libraries(SparkEngine PUBLIC
            "-framework AudioToolbox"
            "-framework AVFoundation"
            "-framework CoreMedia"
            "-framework CoreVideo"
            "-framework VideoToolbox"
            "-framework AppKit"
            "-framework UniformTypeIdentifiers")
endif ()

if (WIN32)
    target_link_libraries(SparkEngine PUBLIC ole32 uuid)
endif ()

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/SparkExecutables.cmake)
