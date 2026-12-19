# Dear ImGui (docking branch) + GLFW/Vulkan backends for Afire tool UI.
set(_AFIRE_CMAKE_MODULE_DIR "${CMAKE_CURRENT_LIST_DIR}")
function(afire_setup_imgui target_name)
    include(FetchContent)
    include("${_AFIRE_CMAKE_MODULE_DIR}/AfireFetchContent.cmake")
    afire_fetchcontent_before_populate()
    FetchContent_Declare(
            imgui
            GIT_REPOSITORY https://github.com/ocornut/imgui.git
            GIT_TAG docking
    )
    FetchContent_MakeAvailable(imgui)

    set(_imgui_root "${imgui_SOURCE_DIR}")
    set(_imgui_glfw_backend_src "${CMAKE_BINARY_DIR}/afire_imgui/imgui_impl_glfw_patched.cpp")
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/afire_imgui")
    set(_imgui_glfw_upstream "${_imgui_root}/backends/imgui_impl_glfw.cpp")
    set(_imgui_glfw_stamp "${CMAKE_BINARY_DIR}/afire_imgui/imgui_impl_glfw.upstream.stamp")
    file(TIMESTAMP "${_imgui_glfw_upstream}" _imgui_upstream_ts UTC)
    set(_patch_imgui_glfw TRUE)
    if (EXISTS "${_imgui_glfw_backend_src}" AND EXISTS "${_imgui_glfw_stamp}")
        file(READ "${_imgui_glfw_stamp}" _old_upstream_ts)
        if (_old_upstream_ts STREQUAL _imgui_upstream_ts)
            set(_patch_imgui_glfw FALSE)
        endif ()
    endif ()
    if (_patch_imgui_glfw)
        file(READ "${_imgui_glfw_upstream}" _afire_imgui_glfw_src)
        string(REPLACE
                "        GLFWwindow* window = (GLFWwindow*)viewport->PlatformHandle;\n\n#ifdef EMSCRIPTEN_USE_EMBEDDED_GLFW3"
                "        GLFWwindow* window = (GLFWwindow*)viewport->PlatformHandle;\n        if (window == nullptr)\n            continue;\n\n#ifdef EMSCRIPTEN_USE_EMBEDDED_GLFW3"
                _afire_imgui_glfw_src "${_afire_imgui_glfw_src}")
        string(REPLACE
                "        GLFWwindow* window = (GLFWwindow*)platform_io.Viewports[n]->PlatformHandle;\n        if (imgui_cursor == ImGuiMouseCursor_None || io.MouseDrawCursor)"
                "        GLFWwindow* window = (GLFWwindow*)platform_io.Viewports[n]->PlatformHandle;\n        if (window == nullptr)\n            continue;\n        if (imgui_cursor == ImGuiMouseCursor_None || io.MouseDrawCursor)"
                _afire_imgui_glfw_src "${_afire_imgui_glfw_src}")
        file(WRITE "${_imgui_glfw_backend_src}" "${_afire_imgui_glfw_src}")
        file(WRITE "${_imgui_glfw_stamp}" "${_imgui_upstream_ts}")
    endif ()

    add_library(afire_imgui STATIC
            "${_imgui_root}/imgui.cpp"
            "${_imgui_root}/imgui_draw.cpp"
            "${_imgui_root}/imgui_tables.cpp"
            "${_imgui_root}/imgui_widgets.cpp"
            "${_imgui_root}/imgui_demo.cpp"
            "${_imgui_glfw_backend_src}"
            "${_imgui_root}/backends/imgui_impl_vulkan.cpp"
    )
    target_include_directories(afire_imgui PUBLIC
            "${_imgui_root}"
            "${_imgui_root}/backends"
    )
    target_link_libraries(afire_imgui PUBLIC glfw Vulkan::Vulkan)
    target_compile_definitions(afire_imgui PUBLIC IMGUI_DISABLE_OBSOLETE_FUNCTIONS=1)

    target_compile_definitions(${target_name} PUBLIC AFIRE_ENABLE_IMGUI=1)
    target_sources(${target_name} PRIVATE
            src/afire/ui/imgui/ImGuiVulkanLayer.cpp
            src/afire/ui/imgui/ImGuiLayerFactory.cpp
    )
    target_link_libraries(${target_name} PRIVATE afire_imgui)
endfunction()
