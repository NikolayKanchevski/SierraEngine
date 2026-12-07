target_sources(SierraEngineEditor PRIVATE
    SlangShaderCompiler.cpp
    SlangShaderCompiler.h
)

# Locate Sierra's shader include directory, which the compiler searches alongside the directory of the shader being compiled
target_compile_definitions(SierraEngineEditor PRIVATE "SRE_SHADER_INCLUDE_DIRECTORY_PATH=\"${SIERRA_ENGINE_DIRECTORY_PATH}/include/SierraEngine\"")

# Link Slang, which the editor's root CMakeLists.txt finds in the Vulkan SDK (Slang loads slang-glslang from next to itself at run time, so nothing links that)
if(TARGET slang::slang)
    target_link_libraries(SierraEngineEditor PRIVATE slang::slang)
else()
    # Without one in the SDK, Slang is built from source (only its compiler library, and as a shared one, as linking all of it into the editor would make every build relink it)
    message(STATUS "[SierraEngineEditor]: Slang was not found in the Vulkan SDK (set VULKAN_SDK or VULKAN_SDK_PATH to it), so it is built from source")
    set(SLANG_DIRECTORY_PATH ../../../../vendor/slang)
    set(SLANG_LIB_TYPE SHARED)
    set(SLANG_EMBED_CORE_MODULE ON)
    set(SLANG_ENABLE_SPLIT_DEBUG_INFO OFF) # Splitting rewrites the library after it is linked, which makes Ninja consider it out of date and relink it on every build
    set(SLANG_SLANG_LLVM_FLAVOR DISABLE)
    set(SLANG_ENABLE_SLANG_GLSLANG ON) # Brings SPIRV-Tools, which Slang optimizes SPIR-V with
    set(SLANG_ENABLE_SLANG_RHI OFF)
    set(SLANG_ENABLE_SLANG_PROXY OFF)
    set(SLANG_ENABLE_GFX OFF)
    set(SLANG_ENABLE_DXIL OFF)
    set(SLANG_ENABLE_SLANGC OFF)
    set(SLANG_ENABLE_SLANGD OFF)
    set(SLANG_ENABLE_SLANGI OFF)
    set(SLANG_ENABLE_SLANGRT OFF)
    set(SLANG_ENABLE_REPLAYER OFF)
    set(SLANG_ENABLE_TESTS OFF)
    set(SLANG_ENABLE_EXAMPLES OFF)
    add_subdirectory(${SLANG_DIRECTORY_PATH} ${CMAKE_BINARY_DIR}/vendor/slang EXCLUDE_FROM_ALL)
    target_link_libraries(SierraEngineEditor PRIVATE slang)

    # Build slang-glslang along with the editor, as Slang only loads it at run time (and so nothing links it)
    add_dependencies(SierraEngineEditor slang-glslang)
endif()

# NOTE: On Windows, the libraries are copied next to the executable by the editor's root CMakeLists.txt, as post-build steps can only be attached to a target from the directory it was created in

# Link SPIRV-Cross (only what translating SPIR-V to Metal requires, as the Metal backend builds on top of the GLSL one), which is taken prebuilt from the Vulkan SDK
# NOTE: Not with MSVC, as the SDK only ships release builds of it there, which do not link into debug builds (their C runtimes differ)
if(NOT MSVC)
    find_package(spirv_cross_core CONFIG QUIET HINTS "${VULKAN_SDK_PATH}" "$ENV{VULKAN_SDK}")
    find_package(spirv_cross_glsl CONFIG QUIET HINTS "${VULKAN_SDK_PATH}" "$ENV{VULKAN_SDK}")
    find_package(spirv_cross_msl CONFIG QUIET HINTS "${VULKAN_SDK_PATH}" "$ENV{VULKAN_SDK}")
endif()

if(NOT spirv_cross_core_FOUND OR NOT spirv_cross_glsl_FOUND OR NOT spirv_cross_msl_FOUND)
    # Without it in the SDK, SPIRV-Cross is built from source (its targets are named the same as the SDK's)
    message(STATUS "[SierraEngineEditor]: SPIRV-Cross was not found in the Vulkan SDK (set VULKAN_SDK or VULKAN_SDK_PATH to it), so it is built from source")
    set(SPIRV_CROSS_DIRECTORY_PATH ../../../../vendor/SPIRV-Cross)
    set(SPIRV_CROSS_STATIC ON)
    set(SPIRV_CROSS_SHARED OFF)
    set(SPIRV_CROSS_CLI OFF)
    set(SPIRV_CROSS_ENABLE_TESTS OFF)
    set(SPIRV_CROSS_ENABLE_GLSL ON)
    set(SPIRV_CROSS_ENABLE_MSL ON)
    set(SPIRV_CROSS_ENABLE_HLSL OFF)
    set(SPIRV_CROSS_ENABLE_CPP OFF)
    set(SPIRV_CROSS_ENABLE_REFLECT OFF)
    set(SPIRV_CROSS_ENABLE_C_API OFF)
    set(SPIRV_CROSS_ENABLE_UTIL OFF)
    set(SPIRV_CROSS_SKIP_INSTALL ON)
    add_subdirectory(${SPIRV_CROSS_DIRECTORY_PATH} ${CMAKE_BINARY_DIR}/vendor/SPIRV-Cross EXCLUDE_FROM_ALL)
endif()
target_link_libraries(SierraEngineEditor PRIVATE spirv-cross-msl spirv-cross-glsl spirv-cross-core)
