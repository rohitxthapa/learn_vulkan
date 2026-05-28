cmake_minimum_required(VERSION 3.15)
project(VulkanProject LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(Vulkan REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)

add_executable(program triangle_learning.cpp)

find_program(GLSLC glslc REQUIRED)

file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/shaders)

add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/shaders/shader.vert.spv
    COMMAND ${GLSLC} -c ${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.vert
            -o ${CMAKE_CURRENT_BINARY_DIR}/shaders/shader.vert.spv
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.vert
)

add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/shaders/shader.frag.spv
    COMMAND ${GLSLC} -c ${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.frag
            -o ${CMAKE_CURRENT_BINARY_DIR}/shaders/shader.frag.spv
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.frag
)

add_custom_target(shaders ALL
    DEPENDS
        ${CMAKE_CURRENT_BINARY_DIR}/shaders/shader.vert.spv
        ${CMAKE_CURRENT_BINARY_DIR}/shaders/shader.frag.spv
)

add_dependencies(program shaders)

target_link_libraries(program PRIVATE
    Vulkan::Vulkan
    glfw
    glm::glm
)
