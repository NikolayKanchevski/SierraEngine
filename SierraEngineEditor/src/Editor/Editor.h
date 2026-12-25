//
// Created by Nikolay Kanchevski on 03.08.24.
//

#pragma once

#include <SierraEngine/src/Rendering/Objects/RenderScene.h>

#include "EditorFrame.h"
#include "EditorThemes.h"
#include "../Core/ApplicationFrame.h"
#include "../Rendering/EntityPicker.h"

#include "Panels/ViewportPanel.h"
#include "Overlays/GizmoOverlay.h"

#include "Panels/LogPanel.h"
#include "Panels/FrameInfoPanel.h"
#include "Panels/HierarchyPanel.h"
#include "Panels/AssetBrowserPanel.h"

namespace SierraEngine
{
    struct EditorCreateInfo
    {
        Sierra::Window& window;
        const Sierra::Device& device;
        Sierra::DestructionScheduler& destructionScheduler;
        const AssetManager& assetManager;
        u32 concurrentFrameCount = 0;

        Scene* scene = nullptr;
        EditorTheme theme = EditorTheme::Dark;
    };

    enum class ViewportID : u32 { };

    class Editor final
    {
    public:
        /* --- TYPE DEFINITIONS --- */
        using ViewportEnumerationPredicate = std::function<void(Viewport&)>;

        /* --- CONSTRUCTORS --- */
        explicit Editor(const ApplicationFrame& applicationFrame, const EditorCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Draw(const ApplicationFrame& applicationFrame, const CommandFrame& commandFrame);
        void Render(const CommandFrame& commandFrame);

        Viewport& CreateViewport(ViewportID& ID, const ViewportCreateInfo& createInfo);
        void ForEachViewport(const ViewportEnumerationPredicate& Predicate);
        bool DestroyViewport(const CommandFrame& commandFrame, ViewportID ID);

        /* --- SETTER METHODS --- */
        void SetScene(Scene* scene);

        /* --- GETTER METHODS --- */
        [[nodiscard]] Scene* GetScene() const { return scene; }
        [[nodiscard]] bool HasScene() const { return scene != nullptr; }
        [[nodiscard]] RenderScene& GetRenderScene() { return renderScene; }

        [[nodiscard]] Viewport* GetViewport(const ViewportID ID) { ViewportPanel* viewportPanel = viewportPanels.GetItem(ID); return viewportPanel != nullptr ? &viewportPanel->GetViewport() : nullptr; }

    private:
        Scene* scene = nullptr;

        ModalManager modalManager = { };

        bool refreshAssetBrowserPanel = false;
        AssetBrowserPanel assetBrowserPanel;

        LogPanel logPanel;
        HierarchyPanel hierarchyPanel = { };
        FrameInfoPanel frameInfoPanel = { };

        RenderScene renderScene; // Viewports, and the renderer they share, must be destroyed before it
        Sierra::HandleManager<ViewportID, ViewportPanel> viewportPanels = { };
        GizmoOperation gizmoOperation = GizmoOperation::Translate;
        EntityPicker entityPicker;

        std::optional<u32> fullscreenViewportIndex = std::nullopt; // Index of the viewport covering the whole window, as shown in the title of its panel

        ImGuiStyle style = { };

        [[nodiscard]] EditorFrame Bind();
        ImGuiID DrawDockSpace(const ApplicationFrame& applicationFrame, const EditorFrame& editorFrame) const;

    };

}
