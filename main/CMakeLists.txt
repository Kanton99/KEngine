include(FetchContent)
set(CMAKE_CXX_STANDARD 23)


project("main")
add_executable(${PROJECT_NAME} "main.cpp")

target_link_libraries(${PROJECT_NAME} PUBLIC KEngine::vkEngine SDL3::SDL3)
target_compile_definitions(${PROJECT_NAME} PRIVATE VULKAN_HPP_NO_CONSTRUCTORS)
