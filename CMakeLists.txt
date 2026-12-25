cmake_minimum_required(VERSION 3.12)

project(TURQUOISEDataFile VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(PROJECT_DIR ${CMAKE_SOURCE_DIR})
set(PROJECT_IMPORT_DIR ${PROJECT_DIR}/import)
set(PROJECT_SOURCE_DIR ${PROJECT_DIR}/src)
set(PROJECT_INCLUDE_DIR ${PROJECT_SOURCE_DIR}/include)

include("${PROJECT_IMPORT_DIR}/import_platform.cmake")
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

set(TQDF_LIB_SOURCES ${PROJECT_SOURCES})

include("${PROJECT_IMPORT_DIR}/import_build.cmake")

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

    set(_TQDF_INSTALL_TARGETS tqdf)
    if(TQDF_BUILD_SHARED)
        list(APPEND _TQDF_INSTALL_TARGETS tqdf_shared)
    endif()

    install(TARGETS ${_TQDF_INSTALL_TARGETS}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    if(EXISTS "${PROJECT_SOURCE_DIR}/tqd.hpp")
        install(FILES "${PROJECT_SOURCE_DIR}/tqd.hpp"
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/tqdf
        )
    endif()

    if(EXISTS "${PROJECT_INCLUDE_DIR}/tqdf/tqd_c.h")
        install(FILES "${PROJECT_INCLUDE_DIR}/tqdf/tqd_c.h"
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
if(TQDF_BUILD_TESTS AND EXISTS "${CMAKE_SOURCE_DIR}/test/cmake/test.cmake")
    include("${CMAKE_SOURCE_DIR}/test/cmake/test.cmake")
endif()

