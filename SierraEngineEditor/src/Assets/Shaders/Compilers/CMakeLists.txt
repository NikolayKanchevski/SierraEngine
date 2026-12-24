target_sources(SierraEngineEditor PRIVATE
    SlangShaderCompiler.cpp
    SlangShaderCompiler.h
)

# Locate Sierra's shader include directory, which the compiler searches alongside the directory of the shader being compiled
target_compile_definitions(SierraEngineEditor PRIVATE
    "SR_SHADER_INCLUDE_DIRECTORY_PATH=\"${SIERRA_DIRECTORY_PATH}/include\""
    "SRE_SHADER_INCLUDE_DIRECTORY_PATH=\"${SIERRA_ENGINE_DIRECTORY_PATH}/include\""
)

# NOTE: Slang and SPIRV-Cross are linked by the editor's root CMakeLists.txt, which takes them from the Vulkan SDK or builds them from source

# HACK: SPIRV-Cross reports translation errors only by throwing, and its C API lacks pad_argument_buffer_resources, so this one file keeps exceptions on to catch them
set_source_files_properties(SlangShaderCompiler.cpp TARGET_DIRECTORY SierraEngineEditor PROPERTIES COMPILE_OPTIONS "$<IF:$<CXX_COMPILER_ID:MSVC>,/EHsc,-fexceptions>")