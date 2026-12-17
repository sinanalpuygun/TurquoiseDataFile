cmake_minimum_required(VERSION 3.12)

project(TURQUOISEDataFile VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(TQDF_ENABLE_INSTALL "Install tqdf static library and headers" ON)
option(TQDF_BUILD_TESTS "Build test sources and enable TQDF_MODE_TEST" OFF)
set(TQDF_MODE "RUN" CACHE STRING "Build mode for executable: TEST, DEV, or RUN")
set_property(CACHE TQDF_MODE PROPERTY STRINGS TEST DEV RUN)

if(UNIX AND NOT APPLE)
    set(TQDF_PLATFORM_LINUX TRUE)
    set(TQDF_PLATFORM_WINDOWS FALSE)
    set(_TQDF_FALLBACK_SECRET_PATH "${CMAKE_BINARY_DIR}")
    message(STATUS "Platform: Linux (UNIX)")
elseif(WIN32)
    set(TQDF_PLATFORM_LINUX FALSE)
    set(TQDF_PLATFORM_WINDOWS TRUE)
    set(_TQDF_FALLBACK_SECRET_PATH "C:/")
    message(STATUS "Platform: Windows (WIN32)")
else()
    set(TQDF_PLATFORM_LINUX FALSE)
    set(TQDF_PLATFORM_WINDOWS FALSE)
    set(_TQDF_FALLBACK_SECRET_PATH "${CMAKE_BINARY_DIR}")
    message(STATUS "Platform: ${CMAKE_SYSTEM_NAME}")
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/secret/local_paths.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/secret/local_paths.cmake")
    message(STATUS "local_paths.cmake loaded")
else()
    message(WARNING "local_paths.cmake not found! Using fallback: ${_TQDF_FALLBACK_SECRET_PATH}")
    set(MY_SECRET_PATH "${_TQDF_FALLBACK_SECRET_PATH}")
endif()

set(PROJECT_DIR ${CMAKE_SOURCE_DIR})
set(PROJECT_IMPORT_DIR ${PROJECT_DIR}/import)
set(PROJECT_SOURCE_DIR ${PROJECT_DIR}/src)
set(PROJECT_INCLUDE_DIR ${PROJECT_SOURCE_DIR}/include)

add_compile_definitions(PROJECT_DIR="${PROJECT_DIR}")

include("${PROJECT_IMPORT_DIR}/import_headers.cmake")
include("${PROJECT_IMPORT_DIR}/import_sources.cmake")

set(_TQDF_ALL_INCLUDE_DIRS
    ${PROJECT_INCLUDE_DIR}
    ${PROJECT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/guard/include
    ${PROJECT_SOURCE_DIR}/parse/include
    ${PROJECT_SOURCE_DIR}/io/include
    ${PROJECT_SOURCE_DIR}/type/include
    ${PROJECT_SOURCE_DIR}/query/include
    ${PROJECT_SOURCE_DIR}/type/model/include
    ${PROJECT_SOURCE_DIR}/parse/model/include
)

# Saf kutuphane ve paket kaynaklari: main.cpp ve tum test/*.cpp dosyalari haric tutulur
set(TQDF_LIB_SOURCES ${PROJECT_SOURCES})
list(FILTER TQDF_LIB_SOURCES EXCLUDE REGEX ".*/src/main\\.cpp$")
list(FILTER TQDF_LIB_SOURCES EXCLUDE REGEX ".*/test/.*\\.cpp$")

add_library(tqdf STATIC ${TQDF_LIB_SOURCES})
add_library(TQDF::tqdf ALIAS tqdf)

target_include_directories(tqdf
    PUBLIC
        $<BUILD_INTERFACE:${_TQDF_ALL_INCLUDE_DIRS}>
        $<INSTALL_INTERFACE:include/tqdf>
)

set(TQDF_EXE_SOURCES ${PROJECT_SOURCES})
list(FILTER TQDF_EXE_SOURCES EXCLUDE REGEX ".*/test/.*\\.cpp$")

if(TQDF_BUILD_TESTS)
    list(APPEND TQDF_EXE_SOURCES
        ${PROJECT_DIR}/test/src/test_io.cpp
        ${PROJECT_DIR}/test/src/test_io_convert.cpp
        ${PROJECT_DIR}/test/src/test_type.cpp
        ${PROJECT_DIR}/test/src/test_parser.cpp
    )
endif()

add_executable(${PROJECT_NAME}
    ${PROJECT_HEADERS}
    ${TQDF_EXE_SOURCES}
)

target_link_libraries(${PROJECT_NAME} PRIVATE TQDF::tqdf)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${_TQDF_ALL_INCLUDE_DIRS}
    ${PROJECT_DIR}/test/include
)

if(TQDF_BUILD_TESTS)
    target_compile_definitions(${PROJECT_NAME} PRIVATE TQDF_MODE_TEST)
elseif(TQDF_MODE STREQUAL "DEV")
    target_compile_definitions(${PROJECT_NAME} PRIVATE TQDF_MODE_DEV)
else()
    target_compile_definitions(${PROJECT_NAME} PRIVATE TQDF_MODE_RUN)
endif()

# include asset
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"
)

if(TQDF_ENABLE_INSTALL)
    include(GNUInstallDirs)

    install(TARGETS tqdf
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    )

    if(EXISTS "${PROJECT_SOURCE_DIR}/tqd.hpp")
        install(FILES "${PROJECT_SOURCE_DIR}/tqd.hpp"
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/tqdf
        )
    endif()

    foreach(_inc_dir IN LISTS _TQDF_ALL_INCLUDE_DIRS)
        if(EXISTS "${_inc_dir}")
            install(DIRECTORY "${_inc_dir}/"
                DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/tqdf
                FILES_MATCHING PATTERN "*.hpp" PATTERN "*.h"
            )
        endif()
    endforeach()
endif()