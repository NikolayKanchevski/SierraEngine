target_sources(SierraEngine PRIVATE
    DrawFrame.h
    Renderer.cpp
    Renderer.h
    RenderingContext.cpp
    RenderingContext.h
)

add_subdirectory(Graph)
add_subdirectory(Objects)
add_subdirectory(Primitives)
