cmake_minimum_required(VERSION 3.12)

project(TURQUOISEDataFile VERSION 0.0.1)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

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

include("${PROJECT_IMPORT_DIR}/import_headers.cmake")
include("${PROJECT_IMPORT_DIR}/import_sources.cmake")

add_executable(${PROJECT_NAME}
    ${PROJECT_HEADERS}
    ${PROJECT_SOURCES}
)

# include asset
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${PROJECT_INCLUDE_DIR}
    ${PROJECT_DIR}/test/include
    ${PROJECT_SOURCE_DIR}/guard/include
    ${PROJECT_SOURCE_DIR}/parse/include
    ${PROJECT_SOURCE_DIR}/io/include
    ${PROJECT_SOURCE_DIR}/type/include
    ${PROJECT_SOURCE_DIR}/type/model/include
    ${PROJECT_SOURCE_DIR}/parse/model/include
)