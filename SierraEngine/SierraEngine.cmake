# === CMAKE SETTINGS === #
cmake_minimum_required(VERSION 3.25)

# === OPTIONS === #
set(SIERRA_ENGINE_APPLICATION_NAME ${PROJECT_NAME} CACHE STRING "Name of the application (used for the binary and code signing).")
set(SIERRA_ENGINE_APPLICATION_ICON_ICO "../media/SierraExecutableIcon.ico" CACHE FILEPATH "Absolute path to an .ico image to use as an icon for the generated binary on non-Apple desktop platforms.")
set(SIERRA_ENGINE_APPLICATION_ICON_ICNS "../media/SierraExecutableIcon.icns" CACHE FILEPATH "Absolute path to an .icns image to use as an icon for the generated binary on Apple platforms.")
set(SIERRA_ENGINE_APPLICATION_ICON_PNG "../media/SierraExecutableIcon.png" CACHE FILEPATH "Absolute path to an .png image to use as an icon for the generated binary on Linux platforms.")

option(SIERRA_ENGINE_BUILD_STATIC_LIBRARY "Whether to build the engine as a static library, which is embedded in the application." OFF)
option(SIERRA_ENGINE_BUILD_SHARED_LIBRARY "Whether to build the engine as a shared library, which is shipped as a separate file (.dll, .dylib, etc.)" OFF)

if(NOT CMAKE_BUILD_TYPE OR CMAKE_BUILD_TYPE STREQUAL "Debug")
    option(SIERRA_ENGINE_ENABLE_LOGGING "Whether to enable Application and Engine logging." ON)
    option(SIERRA_ENGINE_ENABLE_VALIDATION "Whether to enable graphics API validation layers. Do note this option is very likely to cause big memory leaks, due to bugs in graphics API drivers (not on Sierra's end)." ON)
    option(SIERRA_ENGINE_ENABLE_OPTIMIZATIONS "Whether to enable optimizations." OFF)
else()
    option(SIERRA_ENGINE_ENABLE_LOGGING "Whether to enable both Application and Engine logging." OFF)
    option(SIERRA_ENGINE_ENABLE_VALIDATION "Whether to enable graphics API validation layers. Do note this option is very likely to cause big memory leaks, due to bugs in graphics API drivers (not on Sierra's end)." OFF)
    option(SIERRA_ENGINE_ENABLE_OPTIMIZATIONS "Whether to enable optimizations." ON)
endif()

# === INCLUDE CORE LIBRARY === #
set(SIERRA_APPLICATION_NAME ${SIERRA_ENGINE_APPLICATION_NAME})
set(SIERRA_APPLICATION_ICON_ICO ${SIERRA_ENGINE_APPLICATION_ICON_ICO})
set(SIERRA_APPLICATION_ICON_ICNS ${SIERRA_ENGINE_APPLICATION_ICON_ICNS})
set(SIERRA_APPLICATION_ICON_PNG ${SIERRA_ENGINE_APPLICATION_ICON_PNG})

set(SIERRA_BUILD_SHARED_LIBRARY ON)

set(SIERRA_ENABLE_LOGGING ${SIERRA_ENGINE_ENABLE_LOGGING})
set(SIERRA_ENABLE_VALIDATION ${SIERRA_ENGINE_ENABLE_VALIDATION})
set(SIERRA_ENABLE_OPTIMIZATIONS ${SIERRA_ENGINE_ENABLE_OPTIMIZATIONS})

set(SIERRA_ENGINE_DIRECTORY_PATH ${CMAKE_CURRENT_LIST_DIR})
set(SIERRA_ENABLE_IMGUI_EXTENSION ON)
include(../Sierra/Sierra.cmake)

# Validate usage
if((SIERRA_ENGINE_BUILD_STATIC_LIBRARY AND SIERRA_ENGINE_BUILD_SHARED_LIBRARY) OR (NOT SIERRA_ENGINE_BUILD_STATIC_LIBRARY AND NOT SIERRA_ENGINE_BUILD_SHARED_LIBRARY))
    message(FATAL_ERROR "[Sierra Engine]: Illegal build configuration! You must compile with either SIERRA_ENGINE_BUILD_STATIC_LIBRARY or SIERRA_ENGINE_BUILD_SHARED_LIBRARY set, but not both!")
endif()

# Generate library
if(SIERRA_ENGINE_BUILD_STATIC_LIBRARY)
    message(STATUS "[Sierra Engine]: Building Sierra as static library...")
    add_library(SierraEngine STATIC)
elseif(SIERRA_ENGINE_BUILD_SHARED_LIBRARY)
    message(STATUS "[Sierra Engine]: Building Sierra Engine as dynamic library...")
    add_library(SierraEngine SHARED)
endif()

# Determine library output path
set(SIERRA_ENGINE_LIBRARY_OUTPUT_PATH "${CMAKE_BINARY_DIR}/")
if(SIERRA_PLATFORM_macOS)
    set(SIERRA_ENGINE_LIBRARY_OUTPUT_PATH "${CMAKE_BINARY_DIR}/${SIERRA_ENGINE_APPLICATION_NAME}.app/Contents/Frameworks/")
elseif(SIERRA_PLATFORM_iOS)
    set(SIERRA_ENGINE_LIBRARY_OUTPUT_PATH "${CMAKE_BINARY_DIR}/bin/")
endif()

# Assign library output path
set_target_properties(SierraEngine PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${SIERRA_ENGINE_LIBRARY_OUTPUT_PATH}
    LIBRARY_OUTPUT_DIRECTORY ${SIERRA_ENGINE_LIBRARY_OUTPUT_PATH}
    RUNTIME_OUTPUT_DIRECTORY ${SIERRA_ENGINE_LIBRARY_OUTPUT_PATH}
)
SierraSetTargetOptions(SierraEngine)

function(SierraEngineBuildApplication SOURCE_FILES)
    # Create executable
    SierraBuildApplication(${SOURCE_FILES})

    # Build library
    # NOTE: Library is built within the build directory of the application, as building it within its sources would also make every library it adds (relative to where it is built) build within theirs
    add_subdirectory(${SIERRA_ENGINE_DIRECTORY_PATH}/src/ ${CMAKE_BINARY_DIR}/SierraEngine/)

    # Delete static library after build
    if(SIERRA_ENGINE_BUILD_STATIC_LIBRARY)
        add_custom_command(TARGET ${SIERRA_ENGINE_APPLICATION_NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E remove $<TARGET_FILE:SierraEngine>)
    endif()

    # Link core library to engine
    target_link_libraries(SierraEngine PUBLIC Sierra)
    target_include_directories(SierraEngine PUBLIC ${SIERRA_DIRECTORY_PATH}/include/)

    # Link engine library to application
    target_link_libraries(${SIERRA_ENGINE_APPLICATION_NAME} PRIVATE SierraEngine)
    target_include_directories(${SIERRA_ENGINE_APPLICATION_NAME} PRIVATE ${SIERRA_ENGINE_DIRECTORY_PATH}/include/)
endfunction()