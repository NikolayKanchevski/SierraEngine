# Link modules
add_subdirectory(Core)
add_subdirectory(Events)
add_subdirectory(Files)
add_subdirectory(Memory)
add_subdirectory(Platform)
add_subdirectory(Rendering)
add_subdirectory(Utilities)
add_subdirectory(Windowing)

# Link include files
target_sources(Sierra PRIVATE
    srpch.h
    ../include/Sierra/Sierra.h
)

# Link precompiled headers
target_precompile_headers(Sierra PRIVATE "${SIERRA_DIRECTORY_PATH}/src/srpch.h")

# Allow dependents to include individual headers as <Sierra/src/...>
target_include_directories(Sierra PUBLIC "${SIERRA_DIRECTORY_PATH}/..")

# Allow headers shared with shaders to include <Sierra/Sierra.slang>, as shaders do
target_include_directories(Sierra PUBLIC "${SIERRA_DIRECTORY_PATH}/include/")

# Export engine module symbols
if(SIERRA_BUILD_SHARED_LIBRARY)
    target_compile_definitions(Sierra PRIVATE "SR_BUILD_SHARED_LIBRARY")
    target_compile_definitions(Sierra PUBLIC "SR_USE_SHARED_LIBRARY")
endif()

# Compile definitions
target_compile_definitions(Sierra PRIVATE "SR_LIBRARY_IMPLEMENTATION")
if(SIERRA_ENABLE_LOGGING)
    target_compile_definitions(Sierra PUBLIC "SR_ENABLE_LOGGING=1")
else()
    target_compile_definitions(Sierra PUBLIC "SR_ENABLE_LOGGING=0")
endif()
if(SIERRA_ENABLE_VALIDATION)
    target_compile_definitions(Sierra PRIVATE "SR_ENABLE_VALIDATION=1")
else()
    target_compile_definitions(Sierra PRIVATE "SR_ENABLE_VALIDATION=0")
endif()

target_compile_definitions(Sierra PRIVATE "SR_VERSION_MAJOR=1")
target_compile_definitions(Sierra PRIVATE "SR_VERSION_MINOR=0")
target_compile_definitions(Sierra PRIVATE "SR_VERSION_PATCH=0")