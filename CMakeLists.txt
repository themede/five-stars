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

# Superseded and not ported from wip/city-sessions: docs/city/art.md says why.
list(FILTER PERSON_SOURCES EXCLUDE REGEX
    "src/game/(CarBodyModel|PeopleFormat)\\.(cpp|h)$")

# A regex of sources to leave out of this build directory only: modules that are
# being written while something else is being tested.
set(PM_SKIP "" CACHE STRING "Sources to leave out of this build")
if(PM_SKIP)
    list(FILTER PERSON_SOURCES EXCLUDE REGEX "${PM_SKIP}")
endif()

add_executable(person WIN32 ${PERSON_SOURCES})

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/src" FILES ${PERSON_SOURCES})

target_link_libraries(person PRIVATE xaudio2 ws2_32)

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
# Not in a packaged build: it must run from what lies beside it, and carry no
# path of the machine it was built on.
option(PM_PACKAGE "Build for the launcher's archive" OFF)
if(NOT PM_PACKAGE)
    target_compile_definitions(person PRIVATE PM_SHADER_DIR=L\"${CMAKE_CURRENT_SOURCE_DIR}/shaders/\")
else()
    # Players get the whole card and every core (src/gpu/LoadGuard.h).
    target_compile_definitions(person PRIVATE PM_NO_LOAD_GUARD)
endif()
target_compile_definitions(person PRIVATE
    UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)

if(MSVC)
    target_compile_options(person PRIVATE /W3 /permissive- /MP)
    set_target_properties(person PROPERTIES VS_DPI_AWARE "PerMonitor")
endif()

# Every entry point in shaders/spirv.txt becomes shaders/spv/<file>.<entry>.spv
# beside the exe: SPIR-V for Vulkan 1.3, HLSL registers mapped to the
# binding layout of src/gpu/Gfx.h (the same arguments as gpu::shaderArgs()).
# The game loads these; it compiles a source itself (dxcompiler.dll) only
# when the source or something it includes is newer than its .spv.
set(PM_DXC "${PM_VULKAN_SDK}/Bin/dxc.exe")
set(PM_DXC_ARGS -spirv -fspv-target-env=vulkan1.3 -fvk-use-dx-layout -fvk-use-dx-position-w)
# b1 and b2 change every draw and have a set of their own (src/gpu/Gfx.h, kDrawCBFirst).
foreach(i RANGE 0 11)
    if(i EQUAL 1 OR i EQUAL 2)
        math(EXPR b "${i} - 1")
        list(APPEND PM_DXC_ARGS -fvk-bind-register b${i} 0 ${b} 2)
    else()
        list(APPEND PM_DXC_ARGS -fvk-bind-register b${i} 0 ${i} 0)
    endif()
endforeach()
foreach(i RANGE 0 20)
    list(APPEND PM_DXC_ARGS -fvk-bind-register t${i} 0 ${i} 1)
endforeach()
foreach(i RANGE 0 5)
    math(EXPR b "21 + ${i}")
    list(APPEND PM_DXC_ARGS -fvk-bind-register s${i} 0 ${b} 1)
endforeach()
# The ray scene: HLSL space1, descriptor set 3. Shader files called rt_* may
# trace rays, which takes shader model 6.5 (ShaderUtil.cpp decides the same way).
foreach(i RANGE 0 2)
    list(APPEND PM_DXC_ARGS -fvk-bind-register t${i} 1 ${i} 3)
endforeach()
list(APPEND PM_DXC_ARGS -fvk-bind-register s0 1 3 3)
set(PM_SHADERS "${CMAKE_CURRENT_SOURCE_DIR}/shaders")
set(PM_SPV "${CMAKE_CURRENT_BINARY_DIR}/shaders/spv")
file(MAKE_DIRECTORY "${PM_SPV}")
file(GLOB PM_HLSLI CONFIGURE_DEPENDS "${PM_SHADERS}/*.hlsli")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${PM_SHADERS}/spirv.txt")
file(STRINGS "${PM_SHADERS}/spirv.txt" PM_SPIRV_LINES)
set(PM_SPIRV_OUT)
foreach(line ${PM_SPIRV_LINES})
    string(STRIP "${line}" line)
    if(line STREQUAL "" OR line MATCHES "^#")
        continue()
    endif()
    string(REGEX REPLACE "[ 	]+" ";" parts "${line}")
    list(GET parts 0 f)
    list(GET parts 1 e)
    list(GET parts 2 st)
    set(out "${PM_SPV}/${f}.${e}.spv")
    set(sm 6_0)
    if(f MATCHES "^(rt_|hair)")
        set(sm 6_5)
    endif()
    add_custom_command(OUTPUT "${out}"
        COMMAND "${PM_DXC}" -T ${st}_${sm} -E ${e} ${PM_DXC_ARGS} -I "${PM_SHADERS}" -Fo "${out}" "${PM_SHADERS}/${f}"
        DEPENDS "${PM_SHADERS}/${f}" ${PM_HLSLI}
        COMMENT "SPIR-V ${f} ${e}" VERBATIM)
    list(APPEND PM_SPIRV_OUT "${out}")
endforeach()
add_custom_target(person_spirv ALL DEPENDS ${PM_SPIRV_OUT})
add_dependencies(person person_spirv)
if(NOT PM_PACKAGE)
    target_compile_definitions(person PRIVATE PM_SPIRV_DIR=L\"${PM_SPV}/\")
endif()
