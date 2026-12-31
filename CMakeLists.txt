cmake_minimum_required(VERSION 3.25)
project(QuestEngine LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Make sure all the DLLs are next to the exe
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/Bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/Bin)

option(QUEST_STATIC_MODULES "Build engine modules as static libraries" OFF)
option(ENABLE_DEVELOPER_MODE "Turn on developer checks, such as Vulkan validation" OFF)

set(QUEST_APPLICATION Sandbox CACHE STRING "The application Launch runs by default")

include (CMake/QuestModule.cmake)
include (CMake/QuestShaders.cmake)

# SDL3
if (WIN32)
    set(SDL3_DIR ${CMAKE_SOURCE_DIR}/ThirdParty/Engine/SDL3-3.4.8/cmake)
endif()
find_package(SDL3 REQUIRED CONFIG COMPONENTS SDL3-shared)

# Vulkan
find_package(Vulkan REQUIRED)

add_subdirectory(Engine/Core)
add_subdirectory(Engine/ImGui)
add_subdirectory(Engine/Platform)
add_subdirectory(Engine/RHI)
add_subdirectory(Engine/VulkanRHI)
add_subdirectory(Engine/Engine)
add_subdirectory(Engine/Launch)
add_subdirectory(${QUEST_APPLICATION})