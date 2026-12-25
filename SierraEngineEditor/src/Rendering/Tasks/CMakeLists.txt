target_compile_definitions(SierraEngineEditor PRIVATE "SRE_EDITOR_SHADERS_DIRECTORY_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}\"")

add_subdirectory(Anti-Aliasing)
add_subdirectory(Culling)
add_subdirectory(Drawing)
add_subdirectory(Post-Processing)