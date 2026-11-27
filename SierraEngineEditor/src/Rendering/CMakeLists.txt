target_sources(SierraEngineEditor PRIVATE
    EditorSurface.cpp
    EditorSurface.h
    Viewport.cpp
    Viewport.h
)

add_subdirectory(ImGui)
add_subdirectory(Renderers)