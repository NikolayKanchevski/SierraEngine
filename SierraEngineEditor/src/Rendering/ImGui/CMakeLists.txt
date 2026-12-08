# Link ImGui, whose configuration uses Sierra's types
SierraAddVendorLibrary(
    NAME imgui
    DIRECTORY ../../../vendor/imgui
    SOURCES imgui.cpp imgui_demo.cpp imgui_draw.cpp imgui_tables.cpp imgui_widgets.cpp misc/cpp/imgui_stdlib.cpp
    INCLUDE_DIRECTORIES . misc/cpp
    DEFINITIONS "IMGUI_USER_CONFIG=\"../../src/Rendering/ImGui/ImGuiConfiguration.h\""
    LINK_LIBRARIES Sierra
    CONSUMER SierraEngineEditor PRIVATE
)

target_sources(SierraEngineEditor PRIVATE
    ImGuiConfiguration.h
    ImGuiRenderer.h
    ImGuiRenderer.cpp
)