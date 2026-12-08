# Link ImGuizmo, which shares ImGui's configuration through linking to it
SierraAddVendorLibrary(NAME imguizmo DIRECTORY ../../../vendor/imguizmo/src SOURCES ImGuizmo.cpp INCLUDE_DIRECTORIES . LINK_LIBRARIES imgui CONSUMER SierraEngineEditor PRIVATE)

target_sources(SierraEngineEditor PRIVATE
    GizmoOverlay.cpp
    GizmoOverlay.h
)
