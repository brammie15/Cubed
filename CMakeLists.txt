cmake_minimum_required(VERSION 3.31)
project(cubed)

set(CMAKE_CXX_STANDARD 20)

include_directories(BEFORE ${CMAKE_SOURCE_DIR}/src)

set(SRC_ROOT ${CMAKE_SOURCE_DIR}/src)

set(SRC_FILES
    src/main.cpp
    src/App.h src/App.cpp

    src/Core/Device.h src/Core/Device.cpp
    src/Core/Window.h src/Core/Window.cpp

    src/Descriptors/DescriptorPool.h src/Descriptors/DescriptorPool.cpp
    src/Descriptors/DescriptorWriter.h src/Descriptors/DescriptorWriter.cpp
    src/Descriptors/DescriptorSetLayout.h src/Descriptors/DescriptorSetLayout.cpp

    src/Rendering/Pipeline.h src/Rendering/Pipeline.cpp
    src/Rendering/Renderer.h src/Rendering/Renderer.cpp
    src/Rendering/Swapchain.h src/Rendering/Swapchain.cpp

    src/Rendering/Passes/ForwardPass.h src/Rendering/Passes/ForwardPass.cpp

    src/Resources/Buffer.h src/Resources/Buffer.cpp
    src/Resources/Image.h src/Resources/Image.cpp
    src/Resources/Image/ImageView.h src/Resources/Image/ImageView.cpp
    src/Resources/Image/Sampler.h src/Resources/Image/Sampler.cpp
    src/Resources/UniformBuffer.h src/Resources/UniformBuffer.cpp
    src/Resources/HDRI.h src/Resources/HDRI.cpp

    src/Utils/DebugLabel.h src/Utils/DebugLabel.cpp
    src/Utils/DeltaTime.h src/Utils/DeltaTime.cpp
    src/Utils/Camera.h src/Utils/Camera.cpp
    src/Utils/ResourceManager.h src/Utils/ResourceManager.cpp

    src/World/Scene.h src/World/Scene.cpp
    src/World/Chunk.h src/World/Chunk.cpp
    src/World/VoxelWorld.h src/World/VoxelWorld.cpp
)

add_executable(${PROJECT_NAME} ${SRC_FILES})

find_package(Vulkan REQUIRED)

include(cmake/LinkGLFW.cmake)
LinkGLFW(${PROJECT_NAME} PRIVATE)

include(cmake/LinkGLM.cmake)
LinkGLM(${PROJECT_NAME} PUBLIC)

include(cmake/LinkVMA.cmake)
LinkVma(${PROJECT_NAME} PUBLIC)

target_link_libraries(${PROJECT_NAME} PUBLIC Vulkan::Vulkan glfw)


find_program(GLSL_VALIDATOR glslangValidator HINTS /usr/bin /usr/local/bin $ENV{VULKAN_SDK}/Bin/ $ENV{VULKAN_SDK}/Bin32/)

# Define shader source and destination directories
set(SHADER_SRC_DIR "${PROJECT_SOURCE_DIR}/shaders")
set(COMPILED_SHADER_DIR "${PROJECT_SOURCE_DIR}/compiled_shaders")
set(OUTPUT_SHADER_DIR "${CMAKE_BINARY_DIR}/shaders")

# Ensure the compiled shader directory exists
file(MAKE_DIRECTORY ${COMPILED_SHADER_DIR})

file(GLOB_RECURSE GLSL_SOURCE_FILES
        "${SHADER_SRC_DIR}/*.frag"
        "${SHADER_SRC_DIR}/*.vert"
        "${SHADER_SRC_DIR}/*.comp"
)

set(SPIRV_BINARY_FILES "")

foreach (GLSL ${GLSL_SOURCE_FILES})
    get_filename_component(FILE_NAME ${GLSL} NAME)
    set(SPIRV "${COMPILED_SHADER_DIR}/${FILE_NAME}.spv")

    message(STATUS "Compiling shader: ${GLSL} -> ${SPIRV}")

    add_custom_command(
            OUTPUT ${SPIRV}
            COMMAND ${GLSL_VALIDATOR} -V -g ${GLSL} -o ${SPIRV}
            DEPENDS ${GLSL}
    )

    list(APPEND SPIRV_BINARY_FILES ${SPIRV})
endforeach ()

add_custom_target(CompileShaders DEPENDS ${SPIRV_BINARY_FILES})

file(MAKE_DIRECTORY ${OUTPUT_SHADER_DIR})

foreach (SPV ${SPIRV_BINARY_FILES})
    get_filename_component(FILE_NAME ${SPV} NAME)
    add_custom_command(
            TARGET CompileShaders POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SPV} ${OUTPUT_SHADER_DIR}/${FILE_NAME}
            COMMENT "Copying ${FILE_NAME} to output shaders directory"
    )
endforeach ()

add_dependencies(${PROJECT_NAME} CompileShaders)

set(RESOURCE_SRC_DIR "${PROJECT_SOURCE_DIR}/resources")
set(RESOURCE_DST_DIR "${CMAKE_BINARY_DIR}/resources")

add_custom_target(CopyResources ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different  ${RESOURCE_SRC_DIR} ${RESOURCE_DST_DIR}
        COMMENT "Copying resources folder to build directory"
)
add_dependencies(${PROJECT_NAME} CopyResources)

set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${PROJECT_NAME})
