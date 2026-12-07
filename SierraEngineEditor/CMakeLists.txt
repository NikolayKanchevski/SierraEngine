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
# Slang is taken prebuilt from the Vulkan SDK, along with slang-glslang, through which it optimizes SPIR-V with SPIRV-Tools (when the SDK has none, the shader compilers' CMakeLists.txt builds it from source instead)
# NOTE: Found here, so that its targets are visible to both the sources and the post-build steps below
find_package(slang CONFIG QUIET HINTS "${VULKAN_SDK_PATH}" "$ENV{VULKAN_SDK}")

# === LINK SOURCE FILES === #
add_subdirectory(src)

# === COPY RUNTIME LIBRARIES === #
# Windows only looks for libraries next to executables (other platforms find them through the executable's runtime search paths)
# NOTE: Post-build steps can only be attached to a target from the directory it was created in, which is this one
if(WIN32)
    if(TARGET slang::slang)
        add_custom_command(TARGET SierraEngineEditor POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:slang::slang> $<TARGET_FILE:slang::slang-glslang> $<TARGET_FILE_DIR:SierraEngineEditor>)
    else()
        add_custom_command(TARGET SierraEngineEditor POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:slang> $<TARGET_FILE:slang-glslang> $<TARGET_FILE_DIR:SierraEngineEditor>)
    endif()
endif()

# === SET FLAGS === #
set_property(TARGET SierraEngineEditor PROPERTY COMPILE_WARNING_AS_ERROR ON)

# Disable run-time type information
target_compile_options(SierraEngineEditor PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/GR-,-fno-rtti>)
