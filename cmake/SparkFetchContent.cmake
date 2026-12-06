# Faster re-configure when FetchContent deps are already populated (CMake 3.24+).

option(SPARK_FETCHCONTENT_FAST_RECONFIGURE
        "Skip FetchContent update/network checks when dependency sources are already populated"
        ON)

macro(spark_fetchcontent_before_populate)
    if (SPARK_FETCHCONTENT_FAST_RECONFIGURE)
        set(FETCHCONTENT_UPDATES_DISCONNECTED ON)
    endif ()
endmacro()