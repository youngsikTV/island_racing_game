cmake_minimum_required(VERSION 3.16)
project(IslandRacing C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(IslandRacing
    main.cpp
    Terrain.h
)

target_include_directories(IslandRacing PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

find_package(OpenGL REQUIRED)
target_link_libraries(IslandRacing PRIVATE OpenGL::GL)

find_package(glfw3 REQUIRED)
target_link_libraries(IslandRacing PRIVATE glfw)

find_package(assimp REQUIRED)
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
