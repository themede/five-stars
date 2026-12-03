cmake_minimum_required(VERSION 3.20)
project(person CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

file(GLOB_RECURSE PERSON_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h")

add_executable(person WIN32 ${PERSON_SOURCES})

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/src" FILES ${PERSON_SOURCES})

target_link_libraries(person PRIVATE d3d11 dxgi d3dcompiler dxguid xaudio2 ws2_32)

# Vulkan: headers and the shader compiler from the SDK. The loader itself is
# opened at run time (src/gpu/Vk.h), so nothing is linked.
if(DEFINED ENV{VULKAN_SDK})
    file(TO_CMAKE_PATH "$ENV{VULKAN_SDK}" PM_VULKAN_SDK)
else()
    file(GLOB PM_VULKAN_SDKS LIST_DIRECTORIES true "C:/VulkanSDK/*")
    list(SORT PM_VULKAN_SDKS)
    list(GET PM_VULKAN_SDKS -1 PM_VULKAN_SDK)
endif()
if(NOT EXISTS "${PM_VULKAN_SDK}/Include/vulkan/vulkan.h")
    message(FATAL_ERROR "Vulkan SDK not found (set VULKAN_SDK)")
endif()
target_include_directories(person PRIVATE "${PM_VULKAN_SDK}/Include")

# Fallback shader location, so the exe also runs straight out of the build dir.
target_compile_definitions(person PRIVATE
    PM_SHADER_DIR=L\"${CMAKE_CURRENT_SOURCE_DIR}/shaders/\"
    UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)

if(MSVC)
    target_compile_options(person PRIVATE /W3 /permissive- /MP)
    set_target_properties(person PROPERTIES VS_DPI_AWARE "PerMonitor")
endif()

# Copy the shaders next to the executable so the build output is self contained.
add_custom_command(TARGET person POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
            "$<TARGET_FILE_DIR:person>/shaders")
