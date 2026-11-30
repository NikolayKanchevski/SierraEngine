//
// Created by Nikolay Kanchevski on 28.10.25.
//

#pragma once

#include "../../../SierraEngine/src/Rendering/Renderer.h"
#include "EditorCamera.h"

namespace SierraEngine
{

    struct ViewportCreateInfo
    {
        const std::shared_ptr<Renderer>& renderer;
    };

    class Viewport final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit Viewport(const ViewportCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        [[nodiscard]] bool Resize(const DrawFrame& drawFrame, uint32 width, uint32 height);

        void Render(const DrawFrame& drawFrame, const Scene& scene, SceneResources& sceneResources);

        // Stops the viewport from being rendered until it is resized again, while keeping its render target, so that showing it at its previous size recreates nothing
        void Hide() noexcept;

        void DestroyRenderTarget(const DrawFrame& drawFrame);

        /* --- SETTER METHODS --- */
        void SetRenderer(const DrawFrame& drawFrame, const std::shared_ptr<Renderer>& renderer);
        void SetDebugView(RenderDebugView debugView) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsHidden() const noexcept { return dimensions.width == 0 || dimensions.height == 0; }

        [[nodiscard]] uint32 GetWidth() const noexcept { return dimensions.width; }
        [[nodiscard]] uint32 GetHeight() const noexcept { return dimensions.height; }
        [[nodiscard]] Sierra::SampledImageID GetImageID() const noexcept;

        [[nodiscard]] Renderer& GetRenderer() const noexcept { return *renderer; }
        [[nodiscard]] RenderTargetID GetRenderTarget() const noexcept { return renderTarget; }
        [[nodiscard]] RenderDebugView GetDebugView() const noexcept { return debugView; }

        [[nodiscard]] EditorCamera& GetEditorCamera() noexcept { return editorCamera; }
        [[nodiscard]] const EditorCamera& GetEditorCamera() const noexcept { return editorCamera; }

        /* --- COPY SEMANTICS --- */
        Viewport(const Viewport&) = delete;
        Viewport& operator=(const Viewport&) = delete;

        /* --- MOVE SEMANTICS --- */
        Viewport(Viewport&&) noexcept = default;
        Viewport& operator=(Viewport&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~Viewport() noexcept = default;

    private:
        RenderTargetID renderTarget = { };
        std::shared_ptr<Renderer> renderer = nullptr;
        RenderDebugView debugView = RenderDebugView::None;

        EditorCamera editorCamera = { };
        Sierra::Dimensions2D dimensions = { };

    };

}
