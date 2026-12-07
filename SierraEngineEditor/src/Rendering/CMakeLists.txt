target_sources(SierraEngineEditor PRIVATE
    EditorSurface.cpp
    EditorCamera.h
    EditorSurface.h
    EntityPicker.cpp
    EntityPicker.h
    Viewport.cpp
    Viewport.h
)

add_subdirectory(ImGui)
add_subdirectory(Primitives)
add_subdirectory(Renderers)
add_subdirectory(Tasks)