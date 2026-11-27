//
// Created by Nikolay Kanchevski on 3.08.24.
//

#include "Editor.h"

#include "Panels/FrameInfoPanel.h"
#include "Panels/MenuPanel.h"
#include "Panels/ViewportPanel.h"
#include "Panels/HierarchyPanel.h"
#include "Panels/PropertiesPanel.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    Editor::Editor(const ApplicationFrame& applicationFrame, const EditorCreateInfo& createInfo)
        : scene({ .name = "Scene", .device = createInfo.device }),
          assetBrowserPanel(applicationFrame, { .rootDirectoryPath = applicationFrame.project.GetAssetDirectoryPath() }),
          logPanel({ .logger = Sierra::Logger::GetApplicationLogger() })
    {
        style = EditorThemeToImGuiStyle(createInfo.theme);

        createInfo.window.AddEventListener<Sierra::WindowFocusEvent>([this](const Sierra::WindowFocusEvent& event) -> bool
        {
            refreshAssetBrowserPanel = event.IsFocused();
            return false;
        });
    }

    /* --- POLLING METHODS --- */

    void Editor::Draw(const ApplicationFrame& applicationFrame, const DrawFrame& drawFrame)
    {
        ImGui::GetStyle() = style;

        const EditorFrame editorFrame = Bind();
        const ImGuiID dockID = DrawDockSpace(applicationFrame, editorFrame);

        // A fullscreen viewport covers the whole window, so no other panel is drawn
        const bool viewportFullscreen = fullscreenViewportIndex.has_value();
        if (!viewportFullscreen)
        {
            ImGui::SetNextWindowDockID(dockID, ImGuiCond_FirstUseEver);
            hierarchyPanel.Draw(scene);

            ImGui::SetNextWindowDockID(dockID, ImGuiCond_FirstUseEver);
            PropertiesPanel::Draw({ .scene = scene, .selectedEntity = hierarchyPanel.GeSelectedEntity() });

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

        uint32 i = 0;
        std::optional<uint32> nextFullscreenViewportIndex = fullscreenViewportIndex;
        viewports.ForEach([this, dockID, viewportFullscreen, &i, &nextFullscreenViewportIndex, &applicationFrame, &drawFrame](Viewport& viewport) -> void
        {
            const uint32 index = i++;
            const bool fullscreen = fullscreenViewportIndex == index;
            if (viewportFullscreen && !fullscreen)
            {
                viewport.Hide();
                return;
            }

            const std::string title = SR_FORMAT("Viewport [{0}]", index);
            const ViewportPanelDrawInfo drawInfo
            {
                .title = title,
                .viewport = viewport,
                .drawFrame = drawFrame,
                .timeStep = applicationFrame.timeStep,
                .fullscreen = fullscreen
            };

            if (!fullscreen) ImGui::SetNextWindowDockID(dockID, ImGuiCond_FirstUseEver);
            if (ViewportPanel::Draw(drawInfo) != fullscreen) nextFullscreenViewportIndex = !fullscreen ? std::optional(index) : std::nullopt;
        });
        fullscreenViewportIndex = nextFullscreenViewportIndex;

        if (!viewportFullscreen)
        {
            // GPU time is that of every pass measured within the command buffer, the last time it finished executing (none are, on backends which cannot measure them)
            std::optional<Sierra::TimeStep> drawTime = std::nullopt;
            for (const Sierra::TimestampRegion& timestampRegion : drawFrame.commandBuffer.GetTimestampRegions())
            {
                drawTime = drawTime.value_or(Sierra::TimeStep()) + timestampRegion.duration;
            }

            ImGui::SetNextWindowDockID(dockID, ImGuiCond_FirstUseEver);
            frameInfoPanel.Draw({ .frameTime = applicationFrame.timeStep, .drawTime = drawTime });
        }

        modalManager.Draw(applicationFrame, drawFrame);
    }

    Viewport& Editor::CreateViewport(ViewportID& ID, const ViewportCreateInfo& createInfo)
    {
        return viewports.AddItem(ID, createInfo);
    }

    void Editor::ForEachViewport(const ViewportEnumerationPredicate& Predicate)
    {
        viewports.ForEach(Predicate);
    }

    bool Editor::DestroyViewport(const DrawFrame& drawFrame, const ViewportID ID)
    {
        Viewport* viewport = viewports.GetItem(ID);
        if (viewport == nullptr) return false;

        viewport->DestroyRenderTarget(drawFrame);

        // Indices of the viewports after it shift down, so the fullscreen one would change
        fullscreenViewportIndex = std::nullopt;
        return viewports.RemoveItem(ID);
    }

    /* --- PRIVATE METHODS --- */

    EditorFrame Editor::Bind()
    {
        return
        {
            .modalManager = modalManager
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