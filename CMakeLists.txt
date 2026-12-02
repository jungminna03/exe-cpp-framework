cmake_minimum_required(VERSION 3.24)

project(ExeCppFramework
    VERSION 0.1.0
    DESCRIPTION "The thin C++ version of exe-unity-framework: MetaGame -> CoreLoop async flow, hand-written DI (Siv3D + R3Cpp)"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

option(EXE_FRAMEWORK_BUILD_SAMPLE "Build the sample game" ${PROJECT_IS_TOP_LEVEL})

# ---- R3Cpp (https://github.com/jungminna03/R3Cpp) ----
# Set -DR3CPP_SOURCE_DIR=<path> to use a local checkout instead of GitHub.
if(NOT TARGET R3Cpp::R3Cpp)
    include(FetchContent)
    if(R3CPP_SOURCE_DIR)
        FetchContent_Declare(R3Cpp SOURCE_DIR "${R3CPP_SOURCE_DIR}")
    else()
        FetchContent_Declare(R3Cpp
            GIT_REPOSITORY https://github.com/jungminna03/R3Cpp.git
            GIT_TAG        v0.1.2
            GIT_SHALLOW    TRUE)
    endif()
    FetchContent_MakeAvailable(R3Cpp)
endif()

# ---- Siv3D (OpenSiv3D 0.6.16, Windows / MSVC) ----
include(cmake/Siv3D.cmake)

# ---- Framework library ----
file(GLOB_RECURSE EXE_FRAMEWORK_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/framework/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/framework/*.hpp")
add_library(ExeFramework STATIC ${EXE_FRAMEWORK_SOURCES})
add_library(ExeFramework::ExeFramework ALIAS ExeFramework)
target_include_directories(ExeFramework PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/framework")
target_link_libraries(ExeFramework PUBLIC R3Cpp::R3Cpp)
exe_framework_use_siv3d(ExeFramework)

# ---- Sample game ----
if(EXE_FRAMEWORK_BUILD_SAMPLE)
    file(GLOB_RECURSE EXE_SAMPLE_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/sample/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/sample/*.hpp")
    exe_framework_add_game(ExeFrameworkSample
        APP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/App"
        SOURCES ${EXE_SAMPLE_SOURCES})
    target_include_directories(ExeFrameworkSample PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/sample")
endif()
