//
// Created by Nikolay Kanchevski on 24.10.24.
//

#include "ViewportPanel.h"


namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    ViewportPanel::ViewportPanel(const ViewportCreateInfo& createInfo)
        : viewport(createInfo)
    {

    }

    /* --- POLLING METHODS --- */

    bool ViewportPanel::Draw(const ApplicationFrame& applicationFrame, const CommandFrame& commandFrame, const ViewportPanelDrawInfo& drawInfo)
    {
        bool fullscreen = drawInfo.fullscreen;
        clickPosition = std::nullopt;

        // A fullscreen viewport is drawn by a window of its own, covering the whole application window, so that the docked one keeps its place for when it is left
        ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_MenuBar;

        // Keep window in place while gizmo is dragged, as clicking its handles would otherwise also move window
        if (gizmo.IsHovered()) windowFlags |= ImGuiWindowFlags_NoMove;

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
                    if (ImGui::MenuItem("Fullscreen", "F11", fullscreen)) fullscreen = !fullscreen;
                    ImGui::EndMenu();
                }
                ImGui::EndMenuBar();
            }

            // Fullscreen is toggled with F11 while the panel is focused or hovered, and is also left with Escape
            const Sierra::InputManager* inputManager = applicationFrame.inputManager;
            if (inputManager != nullptr && (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) || ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows)))
            {
                if (inputManager->IsKeyPressed(Sierra::Key::F11)) fullscreen = !fullscreen;
                else if (fullscreen && inputManager->IsKeyPressed(Sierra::Key::Escape)) fullscreen = false;
            }

            // NOTE: Available region goes negative once the panel is smaller than its padding (such as when the window shrinks), which must not wrap around when converted
            const ImVec2 availableRegion = ImGui::GetContentRegionAvail();
            const uint32 width = static_cast<uint32>(std::max(availableRegion.x, 0.0f));
            const uint32 height = static_cast<uint32>(std::max(availableRegion.y, 0.0f));

            if (width == 0 || height == 0)
            {
                viewport.Hide();
                ReleaseCursor(applicationFrame);
            }
            else if (viewport.Resize(commandFrame, { width, height }))
            {
                ImGui::Image(ImTextureRef(viewport.GetImageID()->GetValue()), { static_cast<float32>(width), static_cast<float32>(height) });
                const ImVec2 imageMin = ImGui::GetItemRectMin();
                const ImVec2 imageMax = ImGui::GetItemRectMax();

                // Image is only clicked by a left click, which is not dragged, nor begun over gizmo or an item drawn over image (such as view cube)
                const bool imageHovered = ImGui::IsItemHovered() && !ImGui::IsAnyItemHovered();
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) clickBegun = imageHovered && !cursorCaptured && !gizmo.IsHovered();
                if (ImGui::IsMouseReleased(ImGuiMouseButton_Left))
                {
                    if (clickBegun && imageHovered && !ImGui::IsMouseDragPastThreshold(ImGuiMouseButton_Left))
                    {
                        const ImVec2 mousePosition = ImGui::GetMousePos();
                        clickPosition = Vector2((mousePosition.x - imageMin.x) / (imageMax.x - imageMin.x), (mousePosition.y - imageMin.y) / (imageMax.y - imageMin.y));
                    }
                    clickBegun = false;
                }

                Sierra::CursorManager* cursorManager = applicationFrame.cursorManager;
                const Sierra::InputManager* inputManager = applicationFrame.inputManager;
                if (cursorManager != nullptr && inputManager != nullptr)
                {
                    // Cursor positions are in pixels from the bottom-left corner of the window, while ImGui's are in logical units from its top-left one
                    const ImGuiIO& io = ImGui::GetIO();
                    const Vector2Int cursorPosition = cursorManager->GetCursorPosition();
                    const ImVec2 cursor = { static_cast<float32>(cursorPosition.x) / io.DisplayFramebufferScale.x, io.DisplaySize.y - static_cast<float32>(cursorPosition.y) / io.DisplayFramebufferScale.y };

                    const bool hovered = cursor.x >= imageMin.x && cursor.x < imageMax.x && cursor.y >= imageMin.y && cursor.y < imageMax.y;

                    // A right drag begun over the viewport hides the cursor at its center, where it stays until released, however far the mouse is moved
                    if (!cursorCaptured && hovered && inputManager->IsMouseButtonPressed(Sierra::MouseButton::Right))
                    {
                        const float32 centerX = (imageMin.x + imageMax.x) * 0.5f;
                        const float32 centerY = (imageMin.y + imageMax.y) * 0.5f;
                        cursorManager->SetCursorPosition({ static_cast<int32>(centerX * io.DisplayFramebufferScale.x), static_cast<int32>((io.DisplaySize.y - centerY) * io.DisplayFramebufferScale.y) });
                        cursorManager->SetCursorVisibility(false);
                        cursorCaptured = true;
                    }
                    else if (cursorCaptured && !inputManager->IsMouseButtonPressed(Sierra::MouseButton::Right) && !inputManager->IsMouseButtonHeld(Sierra::MouseButton::Right))
                    {
                        ReleaseCursor(applicationFrame);
                    }

                    if (cursorCaptured || hovered)
                    {
                        if (inputManager->IsKeyHeld(Sierra::Key::LeftAlt)) orbitCameraController.Control(applicationFrame, viewport.GetEditorCamera());
                        else flyCameraController.Control(applicationFrame, viewport.GetEditorCamera());
                    }
                }

                imageWindow = ImGui::GetCurrentWindow();
                imagePosition = imageMin;
                imageDimensions = { width, height };
            }
        }
        else
        {
            // Panels which are collapsed, or are docked tabs other than the selected one, are not shown
            viewport.Hide();
            ReleaseCursor(applicationFrame);
        }

        ImGui::End();
        return fullscreen;
    }


    void ViewportPanel::DrawGizmoOverlay(const ViewportPanelGizmoDrawInfo& drawInfo)
    {
        // Only overlay viewports whose image was drawn this frame
        if (imageWindow == nullptr) return;

        // Append to window image was drawn in, so gizmos are drawn over it and hovered along with it
        ImGui::Begin(imageWindow->Name);
        EditorCamera& editorCamera = viewport.GetEditorCamera();
        gizmo.Draw({
            .position = imagePosition,
            .dimensions = imageDimensions,
            .operation = drawInfo.operation,
            .eye = editorCamera.eye,
            .camera = editorCamera.camera,
            .viewDistance = orbitCameraController.GetDistance(),
            .transform = drawInfo.transform,
            .worldTransform = drawInfo.worldTransform
        });
        ImGui::End();

        imageWindow = nullptr;
    }

    /* --- PRIVATE METHODS --- */

    void ViewportPanel::ReleaseCursor(const ApplicationFrame& applicationFrame)
    {
        if (!cursorCaptured) return;
        cursorCaptured = false;

        if (applicationFrame.cursorManager != nullptr) applicationFrame.cursorManager->SetCursorVisibility(true);
    }

}
