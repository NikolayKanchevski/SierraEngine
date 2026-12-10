target_sources(SierraEngineEditor PRIVATE
    SlangShaderCompiler.cpp
    SlangShaderCompiler.h
)

# Locate Sierra's shader include directory, which the compiler searches alongside the directory of the shader being compiled
target_compile_definitions(SierraEngineEditor PRIVATE "SRE_SHADER_INCLUDE_DIRECTORY_PATH=\"${SIERRA_ENGINE_DIRECTORY_PATH}/include/SierraEngine\"")

# Link Slang and SPIRV-Cross, which the editor's root CMakeLists.txt finds in the Vulkan SDK (Slang loads slang-glslang from next to itself at run time, so nothing links that)
# NOTE: On Windows, the libraries are copied next to the executable by the editor's root CMakeLists.txt, as post-build steps can only be attached to a target from the directory it was created in
target_link_libraries(SierraEngineEditor PRIVATE slang::slang spirv-cross-msl spirv-cross-glsl spirv-cross-core)

# HACK: SPIRV-Cross reports translation errors only by throwing, and its C API lacks pad_argument_buffer_resources, so this one file keeps exceptions on to catch them
set_source_files_properties(SlangShaderCompiler.cpp TARGET_DIRECTORY SierraEngineEditor PROPERTIES COMPILE_OPTIONS "$<IF:$<CXX_COMPILER_ID:MSVC>,/EHsc,-fexceptions>")