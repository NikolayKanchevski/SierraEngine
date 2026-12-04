target_sources(SierraEngineEditor PRIVATE
    DeferredRenderTask.cpp
    DeferredRenderTask.h
    EarlyDepthTask.cpp
    EarlyDepthTask.h
    FXAATask.cpp
    FXAATask.h
    ToneMapTask.cpp
    ToneMapTask.h
    TriangleRenderTask.cpp
    TriangleRenderTask.h
)

target_compile_definitions(SierraEngineEditor PRIVATE "SRE_EDITOR_SHADERS_DIRECTORY_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/Shaders\"")