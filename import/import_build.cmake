include_guard(GLOBAL)

option(TQDF_BUILD_SHARED "Build shared library target (tqdf_shared)" OFF)

list(FILTER TQDF_LIB_SOURCES EXCLUDE REGEX ".*/src/main\\.cpp$")
list(FILTER TQDF_LIB_SOURCES EXCLUDE REGEX ".*/src/tqd_c\\.cpp$")
list(FILTER TQDF_LIB_SOURCES EXCLUDE REGEX ".*/src/tqdf_c\\.cpp$")
list(FILTER TQDF_LIB_SOURCES EXCLUDE REGEX ".*/test/.*\\.cpp$")

add_library(tqdf STATIC ${TQDF_LIB_SOURCES})
add_library(TQDF::tqdf ALIAS tqdf)

set_target_properties(tqdf PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)

target_include_directories(tqdf
    PUBLIC
        $<BUILD_INTERFACE:${_TQDF_ALL_INCLUDE_DIRS}>
        $<INSTALL_INTERFACE:include/tqdf>
)

if(TQDF_BUILD_SHARED)
    set(_TQDF_C_SRC "${PROJECT_SOURCE_DIR}/tqd_c.cpp")
    if(NOT EXISTS "${_TQDF_C_SRC}")
        message(FATAL_ERROR "TQDF_BUILD_SHARED is ON, but ${_TQDF_C_SRC} was not found.")
    endif()

    add_library(tqdf_shared SHARED "${_TQDF_C_SRC}")
    add_library(TQDF::tqdf_shared ALIAS tqdf_shared)

    target_link_libraries(tqdf_shared PRIVATE TQDF::tqdf)

    target_include_directories(tqdf
    PUBLIC
        $<BUILD_INTERFACE:${_TQDF_ALL_INCLUDE_DIRS}>
        $<INSTALL_INTERFACE:include/tqdf>
)

    target_compile_definitions(tqdf_shared
        PRIVATE
            TQDF_C_BUILD_SHARED
        INTERFACE
            TQDF_C_USE_SHARED
    )

    set_target_properties(tqdf_shared PROPERTIES
        OUTPUT_NAME "tqdf_shared"
        ARCHIVE_OUTPUT_NAME "tqdf_shared"
        RUNTIME_OUTPUT_NAME "tqdf_shared"
        VERSION ${PROJECT_VERSION}
        SOVERSION 0
        C_VISIBILITY_PRESET hidden
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
        WINDOWS_EXPORT_ALL_SYMBOLS OFF
    )

    if(MSVC)
        set_property(TARGET tqdf tqdf_shared PROPERTY
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL"
        )
    endif()
elseif(MSVC)
    set_property(TARGET tqdf PROPERTY
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL"
    )
endif()

set(TQDF_EXE_SOURCES ${PROJECT_SOURCES})
list(FILTER TQDF_EXE_SOURCES EXCLUDE REGEX ".*/src/tqd_c\\.cpp$")
list(FILTER TQDF_EXE_SOURCES EXCLUDE REGEX ".*/src/tqdf_c\\.cpp$")
list(FILTER TQDF_EXE_SOURCES EXCLUDE REGEX ".*/test/.*\\.cpp$")

if(TQDF_BUILD_TESTS)
    list(APPEND TQDF_EXE_SOURCES
        ${PROJECT_DIR}/test/src/test_io.cpp
        ${PROJECT_DIR}/test/src/test_io_convert.cpp
        ${PROJECT_DIR}/test/src/test_type.cpp
        ${PROJECT_DIR}/test/src/test_parser.cpp
    )
endif()