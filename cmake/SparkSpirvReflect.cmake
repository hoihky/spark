# Optional Khronos SPIRV-Reflect (Vulkan SDK) for layout regression tests.

function(spark_attach_spirv_reflect target)
    set(_roots "")
    if(GLSLANG_VALIDATOR)
        get_filename_component(_bin_dir "${GLSLANG_VALIDATOR}" DIRECTORY)
        get_filename_component(_sdk_from_glslang "${_bin_dir}" DIRECTORY)
        list(APPEND _roots "${_sdk_from_glslang}")
    endif()
    if(DEFINED ENV{VULKAN_SDK})
        list(APPEND _roots
                "$ENV{VULKAN_SDK}"
                "$ENV{VULKAN_SDK}/macOS"
                "$ENV{VULKAN_SDK}/Linux"
                "$ENV{VULKAN_SDK}/Windows")
    endif()

    set(_reflect_c "")
    set(_reflect_h_dir "")
    foreach(_root IN LISTS _roots)
        foreach(_sub IN ITEMS source/SPIRV-Reflect Source/SPIRV-Reflect)
            set(_candidate "${_root}/${_sub}/spirv_reflect.c")
            if(EXISTS "${_candidate}")
                set(_reflect_c "${_candidate}")
                get_filename_component(_reflect_h_dir "${_candidate}" DIRECTORY)
                break()
            endif()
        endforeach()
        if(NOT _reflect_c STREQUAL "")
            break()
        endif()
    endforeach()

    if(_reflect_c STREQUAL "")
        message(STATUS "SPIRV-Reflect not found; SceneModelPushConstants SPIR-V tests will skip")
        target_compile_definitions(${target} PRIVATE SPARK_HAS_SPIRV_REFLECT=0)
        return()
    endif()

    message(STATUS "SPIRV-Reflect: ${_reflect_c}")
    target_sources(${target} PRIVATE "${_reflect_c}")
    target_include_directories(${target} PRIVATE "${_reflect_h_dir}")
    target_compile_definitions(${target} PRIVATE SPARK_HAS_SPIRV_REFLECT=1)
endfunction()