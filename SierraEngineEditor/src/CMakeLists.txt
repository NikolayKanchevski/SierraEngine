# Link modules
add_subdirectory(Assets)
add_subdirectory(Core)
add_subdirectory(Editor)
add_subdirectory(Rendering)

# Link precompiled headers
target_precompile_headers(SierraEngineEditor PRIVATE pch.h)

# Link easy-args
SierraAddVendorLibrary(NAME easy-args DIRECTORY ../vendor/easy-args INCLUDE_DIRECTORIES includes CONSUMER SierraEngineEditor PRIVATE)