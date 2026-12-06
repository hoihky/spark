# Helpers to avoid printing machine-specific absolute paths in CMake log output.

# Sets out_var to a path relative to CMAKE_SOURCE_DIR when possible; otherwise the file name only.
function(spark_path_for_log absolute_path out_var)
    if (NOT IS_ABSOLUTE "${absolute_path}")
        set(${out_var} "${absolute_path}" PARENT_SCOPE)
        return()
    endif ()
    file(RELATIVE_PATH _rel "${CMAKE_SOURCE_DIR}" "${absolute_path}")
    if (_rel MATCHES "^\\.\\.")
        get_filename_component(_rel "${absolute_path}" NAME)
    endif ()
    set(${out_var} "${_rel}" PARENT_SCOPE)
endfunction()