cmake_minimum_required(VERSION 4.3)
set(CMAKE_CXX_STANDARD 23)
project("vkEngine")

find_package(Vulkan REQUIRED)
#find_package(VulkanMemoryAllocator CONFIG REQUIRED)
#find_package(VulkanHeaders CONFIG)
#find_package(fastgltf CONFIG REQUIRED)
#find_package(glm CONFIG REQUIRED)

add_library(
    ${PROJECT_NAME}
    SHARED
    "src/engine.cpp"
		"src/swapchainBuilder.cpp"
		"src/pipelineBuilder.cpp"
		"src/commandBufferHandler.cpp"
		"src/bufferHandling.cpp"
		"src/descriptorsHandler.cpp"
)
add_library(KEngine::vkEngine ALIAS ${PROJECT_NAME})

target_include_directories(
    ${PROJECT_NAME}
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(${PROJECT_NAME} PUBLIC
  glm::glm
  Vulkan::Vulkan
  GPUOpen::VulkanMemoryAllocator
  #fastgltf::fastgltf
  SDL3::SDL3
	VulkanMemoryAllocator-Hpp::VulkanMemoryAllocator-Hpp
)

add_compile_definitions(
    VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1
)
add_compile_definitions(
    VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
)

