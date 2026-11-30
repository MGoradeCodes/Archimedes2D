cmake_minimum_required(VERSION 3.15)
project(archimedes2d VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Bypass MinGW CMake SSL certificate issue
set(CMAKE_TLS_VERIFY OFF)

set(RAYLIB_HOST "https://github.com")
set(RAYLIB_PATH "/raysan5/raylib/archive/refs/tags/5.5.zip")
set(RAYGUI_PATH "/raysan5/raygui/archive/refs/tags/4.0.zip")

include(FetchContent)

# Fetch raylib
FetchContent_Declare(
    raylib
    URL "${RAYLIB_HOST}${RAYLIB_PATH}"
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(raylib)

# Fetch raygui (header-only, no CMake build step needed)
FetchContent_Declare(
    raygui
    URL "${RAYLIB_HOST}${RAYGUI_PATH}"
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(raygui)

file(GLOB_RECURSE SOURCES "src/*.cpp")

add_executable(${PROJECT_NAME} ${SOURCES})

# Expose both your local include folder and raygui's src folder
target_include_directories(${PROJECT_NAME} PRIVATE 
    include 
    "${raygui_SOURCE_DIR}/src"
)
target_include_directories(${PROJECT_NAME} PRIVATE include)
target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE "${raygui_SOURCE_DIR}/src")


target_link_libraries(${PROJECT_NAME} PRIVATE raylib)

add_custom_command(TARGET archimedes2d POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/assets"
    "$<TARGET_FILE_DIR:archimedes2d>/assets"
)

if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE winmm gdi32 opengl32)
endif()
