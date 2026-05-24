cmake_minimum_required(VERSION 3.16)
project(IslandRacing C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(IslandRacing
    main.cpp
    src/stb_image_impl.cpp
    include/Terrain.h
)

target_include_directories(IslandRacing PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

find_package(OpenGL REQUIRED)
target_link_libraries(IslandRacing PRIVATE OpenGL::GL)

# find_package(glfw3 REQUIRED)
include(FetchContent)
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.3.8
)
# GLFW를 빌드할 때 예제나 테스트 코드는 빼고 가볍게 빌드하도록 설정
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

target_link_libraries(IslandRacing PRIVATE glfw)

# find_package(assimp REQUIRED)
FetchContent_Declare(
    assimp
    GIT_REPOSITORY https://github.com/assimp/assimp.git
    GIT_TAG        v5.3.1 # 안정적인 최신 릴리즈 버전
)

# Assimp는 덩치가 커서 빌드가 오래 걸리므로, 불필요한 테스트와 도구 빌드를 끕니다.
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE) # 내장 ZLIB 사용

FetchContent_MakeAvailable(assimp)
target_link_libraries(IslandRacing PRIVATE assimp::assimp)

add_library(glad src/glad.c)
target_include_directories(glad PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)
target_link_libraries(IslandRacing PRIVATE glad)

# Keep runtime assets beside the executable after each build.
add_custom_command(TARGET IslandRacing POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/shaders
        $<TARGET_FILE_DIR:IslandRacing>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/resources
        $<TARGET_FILE_DIR:IslandRacing>/resources
)

target_precompile_headers(IslandRacing PRIVATE
    <vector>
    <iostream>
    <string>
    <algorithm>
    <glad/glad.h>
    <GLFW/glfw3.h>
    <glm/glm.hpp>
)