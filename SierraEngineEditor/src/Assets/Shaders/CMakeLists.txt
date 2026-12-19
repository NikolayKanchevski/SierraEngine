# Slang and SPIRV-Cross are taken prebuilt from the Vulkan SDK when Vulkan is built, which is looked for at VULKAN_SDK, and then at the newest version in the SDK's default install location
# Otherwise, or when the SDK does not provide one of them (its SPIRV-Cross packages are broken on macOS), it is built from source
# NOTE: Found here, so that their targets are visible to the sources below
if(SIERRA_BUILD_VULKAN)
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

    find_package(slang CONFIG QUIET HINTS ${VULKAN_SDK_DIRECTORY_PATHS})
    find_package(spirv_cross_core CONFIG QUIET HINTS ${VULKAN_SDK_DIRECTORY_PATHS})
    find_package(spirv_cross_glsl CONFIG QUIET HINTS ${VULKAN_SDK_DIRECTORY_PATHS})
    find_package(spirv_cross_msl CONFIG QUIET HINTS ${VULKAN_SDK_DIRECTORY_PATHS})
endif()

# Link Slang, along with slang-glslang, through which it optimizes SPIR-V with SPIRV-Tools (Slang loads it from next to itself at run time, so nothing links it)
if(slang_FOUND)
    target_link_libraries(SierraEngineEditor PRIVATE slang::slang)

    # The macOS SDK keeps Slang's headers in a subdirectory of the include directory its package exposes
    cmake_path(SET SLANG_SDK_DIRECTORY_PATH NORMALIZE "${slang_DIR}/../../..")
    if(EXISTS "${SLANG_SDK_DIRECTORY_PATH}/include/slang/slang.h")
        target_include_directories(SierraEngineEditor SYSTEM PRIVATE "${SLANG_SDK_DIRECTORY_PATH}/include/slang")
    endif()
else()
    message(STATUS "[SierraEngineEditor]: Building Slang from source, as no Vulkan SDK provides it")
    set(SLANG_ENABLE_TESTS OFF)
    set(SLANG_ENABLE_EXAMPLES OFF)
    set(SLANG_ENABLE_GFX OFF)
    set(SLANG_ENABLE_SLANG_RHI OFF)
    set(SLANG_ENABLE_SLANGD OFF)
    set(SLANG_ENABLE_SLANGI OFF)
    set(SLANG_ENABLE_SLANGRT OFF)
    set(SLANG_ENABLE_REPLAYER OFF)
    set(SLANG_ENABLE_DXIL OFF)

    SierraAddVendorLibrary(
        NAME slang
        DIRECTORY ../../../vendor/slang
        TARGETS slang
        CONSUMER SierraEngineEditor PRIVATE
    )
    add_library(slang::slang ALIAS slang)
    add_library(slang::slang-glslang ALIAS slang-glslang)
    add_dependencies(SierraEngineEditor slang-glslang)
endif()

# Slang loads slang-glslang from next to itself, so it is copied along with the DLLs the editor links on Windows (from the editor's own directory, which must see its target)
if(slang_FOUND)
    set_target_properties(slang::slang-glslang PROPERTIES IMPORTED_GLOBAL ON)
endif()
set_property(TARGET SierraEngineEditor APPEND PROPERTY SIERRA_RUNTIME_MODULES "$<TARGET_FILE:slang::slang-glslang>")

# Link SPIRV-Cross (only what translating SPIR-V to Metal requires, as the Metal backend builds on top of the GLSL one)
if(spirv_cross_core_FOUND AND spirv_cross_glsl_FOUND AND spirv_cross_msl_FOUND)
    target_link_libraries(SierraEngineEditor PRIVATE spirv-cross-msl spirv-cross-glsl spirv-cross-core)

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
else()
    message(STATUS "[SierraEngineEditor]: Building SPIRV-Cross from source, as no Vulkan SDK provides it")
    set(SPIRV_CROSS_CLI OFF)
    set(SPIRV_CROSS_ENABLE_TESTS OFF)
    set(SPIRV_CROSS_SKIP_INSTALL ON)

    SierraAddVendorLibrary(
        NAME SPIRV-Cross
        DIRECTORY ../../../vendor/SPIRV-Cross
        TARGETS spirv-cross-msl spirv-cross-glsl spirv-cross-core
        CONSUMER SierraEngineEditor PRIVATE
    )
endif()

add_subdirectory(Compilers)
add_subdirectory(Importers)
add_subdirectory(Serializers)