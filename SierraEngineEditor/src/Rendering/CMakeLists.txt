target_sources(SierraEngineEditor PRIVATE
    EditorSurface.cpp
    EditorCamera.h
    EditorSurface.h
    Viewport.cpp
    Viewport.h
)

add_subdirectory(ImGui)
add_subdirectory(Renderers)