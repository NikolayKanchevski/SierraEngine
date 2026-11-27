//
// Created by Nikolay Kanchevski on 24.10.24.
//

#include "ViewportPanel.h"

namespace SierraEngine
{

    bool ViewportPanel::Draw(const ViewportPanelDrawInfo& drawInfo)
    {
        Viewport& viewport = drawInfo.viewport;
        bool fullscreen = drawInfo.fullscreen;

        // A fullscreen viewport is drawn by a window of its own, covering the whole application window, so that the docked one keeps its place for when it is left
        ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_MenuBar;
        const std::string fullscreenTitle = SR_FORMAT("{0}##Fullscreen", drawInfo.title);
        if (fullscreen)
        {
            const ImGuiViewport* mainViewport = ImGui::GetMainViewport();
            ImGui::SetNextWindowViewport(mainViewport->ID);
            ImGui::SetNextWindowPos(mainViewport->Pos);
            ImGui::SetNextWindowSize(mainViewport->Size);

            windowFlags |= ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings;
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { 0.0f, 0.0f });
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        }

        const bool visible = ImGui::Begin(fullscreen ? fullscreenTitle.c_str() : drawInfo.title.data(), nullptr, windowFlags);
        if (fullscreen) ImGui::PopStyleVar(3);

        if (visible)
        {
            if (ImGui::BeginMenuBar())
            {
                if (ImGui::BeginMenu("View"))
                {
                    constexpr std::array<std::pair<RenderDebugView, std::string_view>, 5> DEBUG_VIEWS
                    {{
                        { RenderDebugView::None, "Final" },
                        { RenderDebugView::Albedo, "Albedo" },
                        { RenderDebugView::Normal, "Normal" },
                        { RenderDebugView::Depth, "Depth" },
                        { RenderDebugView::Position, "Position" }
                    }};

                    for (const auto& [debugView, name] : DEBUG_VIEWS)
                    {
                        if (ImGui::MenuItem(name.data(), nullptr, viewport.GetDebugView() == debugView)) viewport.SetDebugView(debugView);
                    }

                    ImGui::Separator();
                    if (ImGui::MenuItem("Fullscreen", "F11", fullscreen)) fullscreen = !fullscreen;

                    ImGui::EndMenu();
                }
                ImGui::EndMenuBar();
            }

            // Fullscreen is toggled with F11 while the panel is focused or hovered, and is also left with Escape
            if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) || ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows))
            {
                if (ImGui::IsKeyPressed(ImGuiKey_F11, false)) fullscreen = !fullscreen;
                else if (fullscreen && ImGui::IsKeyPressed(ImGuiKey_Escape, false)) fullscreen = false;
            }

            // NOTE: Available region goes negative once the panel is smaller than its padding (such as when the window shrinks), which must not wrap around when converted
            const ImVec2 availableRegion = ImGui::GetContentRegionAvail();
            const uint32 width = static_cast<uint32>(std::max(availableRegion.x, 0.0f));
            const uint32 height = static_cast<uint32>(std::max(availableRegion.y, 0.0f));

            if (width == 0 || height == 0)
            {
                viewport.Hide();
            }
            else if (viewport.Resize(drawInfo.drawFrame, width, height))
            {
                ImGui::Image(ImTextureRef(viewport.GetImageID().GetValue()), { static_cast<float32>(width), static_cast<float32>(height) });
                if (ImGui::IsWindowHovered() && ImGui::IsMouseDown(ImGuiMouseButton_Right))
                {
                    constexpr float32 CAMERA_MOVE_SPEED = 15.0f; // Units per second
                    constexpr float32 CAMERA_LOOK_SPEED = 0.20f; // Degrees per pixel moved, which (unlike movement) must not be scaled by time, as the mouse delta already is this frame's movement

                    Transform& transform = viewport.GetTransform();
                    transform.SetRotation(transform.GetRotation() + Vector3(ImGui::GetIO().MouseDelta.x, -ImGui::GetIO().MouseDelta.y, 0) * CAMERA_LOOK_SPEED);

                    const float32 moveDistance = CAMERA_MOVE_SPEED * drawInfo.timeStep;
                    if (ImGui::IsKeyDown(ImGuiKey_W)) transform.SetPosition(transform.GetPosition() + transform.GetForwardDirection() * moveDistance);
                    if (ImGui::IsKeyDown(ImGuiKey_S)) transform.SetPosition(transform.GetPosition() + transform.GetBackwardDirection() * moveDistance);
                    if (ImGui::IsKeyDown(ImGuiKey_A)) transform.SetPosition(transform.GetPosition() + transform.GetLeftDirection() * moveDistance);
                    if (ImGui::IsKeyDown(ImGuiKey_D)) transform.SetPosition(transform.GetPosition() + transform.GetRightDirection() * moveDistance);
                    if (ImGui::IsKeyDown(ImGuiKey_E) || ImGui::IsKeyDown(ImGuiKey_Space))    transform.SetPosition(transform.GetPosition() + transform.GetUpDirection() * moveDistance);
                    if (ImGui::IsKeyDown(ImGuiKey_Q) || ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) transform.SetPosition(transform.GetPosition() + transform.GetDownDirection() * moveDistance);
                }
            }
        }
        else
        {
            // Panels which are collapsed, or are docked tabs other than the selected one, are not shown
            viewport.Hide();
        }

        ImGui::End();
        return fullscreen;
    }

}
