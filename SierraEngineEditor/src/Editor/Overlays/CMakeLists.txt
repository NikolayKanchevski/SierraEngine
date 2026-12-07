# ImGuizmo is compiled into the editor, as it must share ImGui's user configuration
set(IMGUIZMO_DIRECTORY_PATH ../../../vendor/imguizmo/src)
set(IMGUIZMO_SOURCE_FILES
    ${IMGUIZMO_DIRECTORY_PATH}/ImGuizmo.h
    ${IMGUIZMO_DIRECTORY_PATH}/ImGuizmo.cpp
)
target_sources(SierraEngineEditor PRIVATE ${IMGUIZMO_SOURCE_FILES})
target_include_directories(SierraEngineEditor PRIVATE ${IMGUIZMO_DIRECTORY_PATH})

target_sources(SierraEngineEditor PRIVATE
    GizmoOverlay.cpp
    GizmoOverlay.h
)
