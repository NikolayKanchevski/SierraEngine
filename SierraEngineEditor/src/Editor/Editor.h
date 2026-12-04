//
// Created by Nikolay Kanchevski on 3.08.24.
//

#pragma once

#include "EditorFrame.h"
#include "EditorThemes.h"
#include "../Core/ApplicationFrame.h"

#include "Panels/ViewportPanel.h"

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

        uint32 concurrentFrameCount = 0;

        Scene* scene = nullptr;
        EditorTheme theme = EditorTheme::Dark;
    };

    struct ViewportID : Sierra::Handle<uint32> { };

    class Editor final
    {
    public:
        /* --- TYPE DEFINITIONS --- */
        using ViewportEnumerationPredicate = std::function<void(Viewport&)>;

        /* --- CONSTRUCTORS --- */
        explicit Editor(const ApplicationFrame& applicationFrame, const EditorCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Draw(const ApplicationFrame& applicationFrame, const DrawFrame& drawFrame);

        Viewport& CreateViewport(ViewportID& ID, const ViewportCreateInfo& createInfo);
        void ForEachViewport(const ViewportEnumerationPredicate& Predicate);
        bool DestroyViewport(const DrawFrame& drawFrame, ViewportID ID);

        /* --- SETTER METHODS --- */
        void SetScene(Scene* scene) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] Scene* GetScene() const noexcept { return scene; }
        [[nodiscard]] bool HasScene() const noexcept { return scene != nullptr; }

        [[nodiscard]] RenderScene& GetSceneResources() noexcept { return sceneResources; }
        [[nodiscard]] Viewport* GetViewport(const ViewportID ID) noexcept { ViewportPanel* viewportPanel = viewportPanels.GetItem(ID); return viewportPanel != nullptr ? &viewportPanel->GetViewport() : nullptr; }

        /* --- COPY SEMANTICS --- */
        Editor(const Editor&) = delete;
        Editor& operator=(const Editor&) = delete;

        /* --- MOVE SEMANTICS --- */
        Editor(Editor&&) noexcept = default;
        Editor& operator=(Editor&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~Editor() noexcept = default;

    private:
        Scene* scene = nullptr;
        RenderScene sceneResources;

        ModalManager modalManager = { };

        bool refreshAssetBrowserPanel = false;
        AssetBrowserPanel assetBrowserPanel;

        LogPanel logPanel;
        HierarchyPanel hierarchyPanel = { };
        FrameInfoPanel frameInfoPanel = { };

        Sierra::HandleManager<ViewportID, ViewportPanel> viewportPanels = { };
        std::optional<uint32> fullscreenViewportIndex = std::nullopt; // Index of the viewport covering the whole window, as shown in the title of its panel

        ImGuiStyle style = { };

        [[nodiscard]] EditorFrame Bind();
        ImGuiID DrawDockSpace(const ApplicationFrame& applicationFrame, const EditorFrame& editorFrame) const;

    };

}
