//
// Created by Nikolay Kanchevski on 03.08.24.
//

#include "Editor.h"

#include <ImGuizmo.h>
#include <SierraEngine/src/Scene/Components/WorldTransform.h>

#include "Panels/FrameInfoPanel.h"
#include "Panels/MenuPanel.h"
#include "Panels/ViewportPanel.h"
#include "Panels/HierarchyPanel.h"
#include "Panels/PropertiesPanel.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    Editor::Editor(const ApplicationFrame& applicationFrame, const EditorCreateInfo& createInfo)
        : scene(createInfo.scene),
          assetBrowserPanel(applicationFrame, { .rootDirectoryPath = applicationFrame.project.GetAssetDirectoryPath() }),
          logPanel({ .logger = Sierra::Logger::GetApplicationLogger() }),
          renderScene({ .device = createInfo.device, .destructionScheduler = createInfo.destructionScheduler, .assetManager = createInfo.assetManager, .concurrentFrameCount = createInfo.concurrentFrameCount }),
          entityPicker({ .concurrentFrameCount = createInfo.concurrentFrameCount })
    {
        style = EditorThemeToImGuiStyle(createInfo.theme);

        createInfo.window.AddEventListener<Sierra::WindowFocusEvent>([this](const Sierra::WindowFocusEvent& event) -> bool
        {
            refreshAssetBrowserPanel = event.IsFocused();
            return false;
        });
    }

    /* --- POLLING METHODS --- */

    void Editor::Draw(const ApplicationFrame& applicationFrame, const CommandFrame& commandFrame)
    {
        ImGui::GetStyle() = style;

        const EditorFrame editorFrame = Bind();
        const ImGuiID dockID = DrawDockSpace(applicationFrame, editorFrame);

        // Select entity picked by a viewport click some frames ago, whose ID has been read back by now
        if (const std::optional<EntityPick> pick = entityPicker.Update(); pick.has_value() && scene != nullptr)
        {
            // Clicking where no entity is drawn clears selection, unless it is being added to
            if (pick->entity.has_value() && scene->EntityExists(*pick->entity)) hierarchyPanel.SelectEntity(*pick->entity, pick->additive);
            else if (!pick->additive) hierarchyPanel.ClearSelection();
        }

        // A fullscreen viewport covers the whole window, so no other panel is drawn
        const bool viewportFullscreen = fullscreenViewportIndex.has_value();
        if (!viewportFullscreen)
        {
            if (scene != nullptr)
            {
                ImGui::SetNextWindowDockID(dockID, ImGuiCond_FirstUseEver);
                hierarchyPanel.Draw(*scene);

                ImGui::SetNextWindowDockID(dockID, ImGuiCond_FirstUseEver);
                PropertiesPanel::Draw({ .scene = *scene, .assetManager = applicationFrame.assetManager, .selectedEntity = hierarchyPanel.GeSelectedEntity() });
            }

            if (refreshAssetBrowserPanel)
            {
                assetBrowserPanel.Refresh(applicationFrame);
                refreshAssetBrowserPanel = false;
            }

            ImGui::SetNextWindowDockID(dockID, ImGuiCond_FirstUseEver);
            assetBrowserPanel.Draw(applicationFrame, editorFrame);

            ImGui::SetNextWindowDockID(dockID, ImGuiCond_FirstUseEver);
            logPanel.Draw();
        }

        u32 i = 0;
        std::optional<u32> nextFullscreenViewportIndex = fullscreenViewportIndex;
        viewportPanels.ForEach([this, dockID, viewportFullscreen, &i, &nextFullscreenViewportIndex, &applicationFrame, &commandFrame](ViewportPanel& viewportPanel) -> void
        {
            const u32 index = i++;
            const bool fullscreen = fullscreenViewportIndex == index;
            if (viewportFullscreen && !fullscreen)
            {
                viewportPanel.GetViewport().Hide();
                return;
            }

            const std::string title = SR_FORMAT("Viewport [{0}]", index);
            const ViewportPanelDrawInfo drawInfo
            {
                .title = title.c_str(),
                .fullscreen = fullscreen
            };

            if (!fullscreen) ImGui::SetNextWindowDockID(dockID, ImGuiCond_FirstUseEver);
            if (viewportPanel.Draw(applicationFrame, commandFrame, drawInfo) != fullscreen) nextFullscreenViewportIndex = !fullscreen ? std::optional(index) : std::nullopt;
        });
        fullscreenViewportIndex = nextFullscreenViewportIndex;

        // Draw gizmos once every viewport is drawn, as ImGuizmo tracks which of them is hovered across a frame it begins
        ImGuizmo::BeginFrame();

        // Switch operation of every gizmo, unless typing, flying camera (which also uses W and E), or dragging a gizmo
        if (!ImGui::GetIO().WantTextInput && !ImGui::IsMouseDown(ImGuiMouseButton_Right) && !ImGuizmo::IsUsingAny())
        {
            if (ImGui::IsKeyPressed(ImGuiKey_V, false)) gizmoOperation = GizmoOperation::Translate;
            if (ImGui::IsKeyPressed(ImGuiKey_R, false)) gizmoOperation = GizmoOperation::Rotate;
            if (ImGui::IsKeyPressed(ImGuiKey_S, false)) gizmoOperation = GizmoOperation::Scale;
            if (ImGui::IsKeyPressed(ImGuiKey_U, false)) gizmoOperation = GizmoOperation::Universal;
        }

        Transform* selectedTransform = nullptr;
        const WorldTransform* selectedWorldTransform = nullptr;
        if (const std::optional<EntityID> selectedEntity = hierarchyPanel.GeSelectedEntity(); scene != nullptr && selectedEntity.has_value())
        {
            selectedTransform = scene->GetComponent<Transform>(*selectedEntity);
            selectedWorldTransform = scene->GetComponent<WorldTransform>(*selectedEntity);
        }

        viewportPanels.ForEach([this, selectedTransform, selectedWorldTransform](ViewportPanel& viewportPanel) -> void
        {
            viewportPanel.DrawGizmoOverlay({ .operation = gizmoOperation, .transform = selectedTransform, .worldTransform = selectedWorldTransform });
        });

        if (!viewportFullscreen)
        {
            // GPU time is that of every pass measured within the command buffer, the last time it finished executing (none are, on backends which cannot measure them)
            std::optional<Sierra::TimeStep> drawTime = std::nullopt;
            for (const Sierra::TimestampRegion& timestampRegion : commandFrame.commandBuffer.GetTimestampRegions())
            {
                drawTime = drawTime.value_or(Sierra::TimeStep { }) + timestampRegion.duration;
            }

            ImGui::SetNextWindowDockID(dockID, ImGuiCond_FirstUseEver);
            frameInfoPanel.Draw({ .platformContext = applicationFrame.platformContext, .frameTime = applicationFrame.timeStep, .device = commandFrame.device, .drawTime = drawTime });
        }

        modalManager.Draw(applicationFrame, commandFrame);
    }

    void Editor::Render(const CommandFrame& commandFrame)
    {
        if (!HasScene()) return;

        // Rebuilt from the scene every frame, before viewports update their views of it
        renderScene.Update(*scene);

        u32 viewportIndex = 0;
        viewportPanels.ForEach([this, &commandFrame, &viewportIndex](ViewportPanel& viewportPanel) -> void
        {
            const u32 index = viewportIndex++;
            Viewport& viewport = viewportPanel.GetViewport();
            if (viewport.IsHidden()) return;

            commandFrame.commandBuffer.BeginTimestampRegion(SR_FORMAT("Viewport [{0}]", index));
            viewport.Render(commandFrame);
            commandFrame.commandBuffer.EndTimestampRegion();

            // Pick entity where viewport was clicked, now that its entity IDs are drawn
            const std::optional<f32x2> clickPosition = viewportPanel.GetClickPosition();
            const std::optional<RenderTargetID> renderTarget = viewport.GetRenderTarget();
            if (!clickPosition.has_value() || !renderTarget.has_value()) return;

            if (const Sierra::Image* entityIDs = viewport.GetRenderer().GetRenderTargetEntityIDs(*renderTarget); entityIDs != nullptr)
            {
                const bool additive = ImGui::IsKeyDown(ImGuiKey_LeftCtrl) || ImGui::IsKeyDown(ImGuiKey_LeftSuper);
                entityPicker.Pick(commandFrame, *entityIDs, *clickPosition, additive);
            }
        });
    }

    Viewport& Editor::CreateViewport(ViewportID& ID, const ViewportCreateInfo& createInfo)
    {
        return viewportPanels.AddItem(ID, createInfo).GetViewport();
    }

    void Editor::ForEachViewport(const ViewportEnumerationPredicate& Predicate)
    {
        viewportPanels.ForEach([&Predicate](ViewportPanel& viewportPanel) -> void { Predicate(viewportPanel.GetViewport()); });
    }

    bool Editor::DestroyViewport(const CommandFrame& commandFrame, const ViewportID ID)
    {
        ViewportPanel* viewportPanel = viewportPanels.GetItem(ID);
        if (viewportPanel == nullptr) return false;

        viewportPanel->GetViewport().DestroyRenderTarget(commandFrame);

        // Indices of the viewports after it shift down, so the fullscreen one would change
        fullscreenViewportIndex = std::nullopt;
        return viewportPanels.RemoveItem(ID);
    }

    /* --- SETTER METHODS --- */

    void Editor::SetScene(Scene* givenScene)
    {
        scene = givenScene;
    }

    /* --- PRIVATE METHODS --- */

    EditorFrame Editor::Bind()
    {
        return
        {
            .modalManager = modalManager,
            .scene = scene
        };
    }

    ImGuiID Editor::DrawDockSpace(const ApplicationFrame& applicationFrame, const EditorFrame& editorFrame) const
    {
        const ImGuiID dockID = ImGui::GetID("Dockspace");

        // Under a fullscreen viewport, the dock space (along with the menu bar above it) is only kept alive, so panels docked into it stay where they are
        if (fullscreenViewportIndex.has_value())
        {
            ImGui::DockSpace(dockID, { 0.0f, 0.0f }, ImGuiDockNodeFlags_KeepAliveOnly);
            return dockID;
        }

        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowViewport(viewport->ID);
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { 0.0f, 0.0f });
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);

        // Create docked viewport
        ImGui::Begin("##BackgroundViewport", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_MenuBar);
        ImGui::PopStyleVar(2);

        MenuPanel::Draw(applicationFrame, editorFrame);

        #if defined(__clang__)
            #pragma clang diagnostic push
            #pragma clang diagnostic ignored "-Wdeprecated-enum-enum-conversion"
        #endif
        ImGui::DockSpace(dockID, { 0.0f, 0.0f }, static_cast<ImGuiDockNodeFlags>(ImGuiDockNodeFlags_NoWindowMenuButton) | ImGuiDockNodeFlags_PassthruCentralNode);
        #if defined(__clang__)
            #pragma clang diagnostic pop
        #endif

        ImGui::End();

        return dockID;
    }


}