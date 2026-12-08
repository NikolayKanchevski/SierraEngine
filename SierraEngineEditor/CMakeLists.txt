# === PROJECT SETTINGS === #
cmake_minimum_required(VERSION 3.22)
project(SierraEngineEditor)

# === CONFIGURE SIERRA ENGINE === #
set(SIERRA_ENGINE_ENABLE_LOGGING ON)
set(SIERRA_ENGINE_BUILD_SHARED_LIBRARY ON)

# === INCLUDE SIERRA ENGINE === #
set(CMAKE_CXX_STANDARD 20)
include(../SierraEngine/SierraEngine.cmake)

# === BUILD APPLICATION === #
SierraEngineBuildApplication(src/EntryPoint.cpp)

# === FIND DEPENDENCIES === #
# Slang and SPIRV-Cross are taken prebuilt from the Vulkan SDK, which is looked for at VULKAN_SDK, and then at the newest version in the SDK's default install location
# NOTE: Found here, so that their targets are visible to both the sources and the post-build steps below
if(WIN32)
    file(GLOB VULKAN_SDK_DIRECTORY_PATHS "C:/VulkanSDK/*")
elseif(APPLE)
    file(GLOB VULKAN_SDK_DIRECTORY_PATHS "$ENV{HOME}/VulkanSDK/*/macOS")
else()
    file(GLOB VULKAN_SDK_DIRECTORY_PATHS "$ENV{HOME}/VulkanSDK/*/${CMAKE_SYSTEM_PROCESSOR}")
endif()
list(SORT VULKAN_SDK_DIRECTORY_PATHS COMPARE NATURAL ORDER DESCENDING)
if(DEFINED ENV{VULKAN_SDK})
    list(PREPEND VULKAN_SDK_DIRECTORY_PATHS "$ENV{VULKAN_SDK}")
endif()

# Find Slang, along with slang-glslang, through which it optimizes SPIR-V with SPIRV-Tools
find_package(slang CONFIG QUIET HINTS ${VULKAN_SDK_DIRECTORY_PATHS})
if(NOT slang_FOUND)
    message(FATAL_ERROR "[SierraEngineEditor]: Slang was not found, as no Vulkan SDK was (install one, or set VULKAN_SDK to it)!")
endif()

# Find SPIRV-Cross (only what translating SPIR-V to Metal requires, as the Metal backend builds on top of the GLSL one)
find_package(spirv_cross_core CONFIG QUIET HINTS ${VULKAN_SDK_DIRECTORY_PATHS})
find_package(spirv_cross_glsl CONFIG QUIET HINTS ${VULKAN_SDK_DIRECTORY_PATHS})
find_package(spirv_cross_msl CONFIG QUIET HINTS ${VULKAN_SDK_DIRECTORY_PATHS})
if(NOT spirv_cross_core_FOUND OR NOT spirv_cross_glsl_FOUND OR NOT spirv_cross_msl_FOUND)
    message(FATAL_ERROR "[SierraEngineEditor]: SPIRV-Cross was not found in the Vulkan SDK!")
endif()

# MSVC debug builds link the SDK's debug builds of SPIRV-Cross (its "Debuggable Shader API Libraries" component), as release ones use a different C runtime
if(MSVC)
    foreach(SPIRV_CROSS_TARGET spirv-cross-core spirv-cross-glsl spirv-cross-msl)
        get_target_property(SPIRV_CROSS_LIBRARY_PATH ${SPIRV_CROSS_TARGET} IMPORTED_LOCATION_RELEASE)
        string(REGEX REPLACE "\\.lib$" "d.lib" SPIRV_CROSS_DEBUG_LIBRARY_PATH "${SPIRV_CROSS_LIBRARY_PATH}")
        if(EXISTS "${SPIRV_CROSS_DEBUG_LIBRARY_PATH}")
            set_property(TARGET ${SPIRV_CROSS_TARGET} APPEND PROPERTY IMPORTED_CONFIGURATIONS DEBUG)
            set_target_properties(${SPIRV_CROSS_TARGET} PROPERTIES IMPORTED_LOCATION_DEBUG "${SPIRV_CROSS_DEBUG_LIBRARY_PATH}")
        elseif(CMAKE_BUILD_TYPE STREQUAL "Debug")
            message(FATAL_ERROR "[SierraEngineEditor]: Debug builds require the Vulkan SDK's \"Debuggable Shader API Libraries\" component, which provides ${SPIRV_CROSS_DEBUG_LIBRARY_PATH}!")
        endif()
    endforeach()
endif()

# === LINK SOURCE FILES === #
add_subdirectory(src)

# === COPY RUNTIME LIBRARIES === #
# Windows only looks for libraries next to executables (other platforms find them through the executable's runtime search paths)
# NOTE: Post-build steps can only be attached to a target from the directory it was created in, which is this one
if(WIN32)
    add_custom_command(TARGET SierraEngineEditor POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:slang::slang> $<TARGET_FILE:slang::slang-glslang> $<TARGET_FILE_DIR:SierraEngineEditor>)
endif()

# === SET FLAGS === #
set_property(TARGET SierraEngineEditor PROPERTY COMPILE_WARNING_AS_ERROR ON)

# Disable run-time type information
target_compile_options(SierraEngineEditor PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/GR-,-fno-rtti>)
