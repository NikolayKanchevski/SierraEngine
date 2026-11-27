target_sources(SierraEngineEditor PRIVATE
    DeferredRenderer.cpp
    DeferredRenderer.h
    TriangleRenderer.cpp
    TriangleRenderer.h
)

target_compile_definitions(SierraEngineEditor PRIVATE "SR_EDITOR_RENDERER_SHADER_DIRECTORY_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/Shaders\"")