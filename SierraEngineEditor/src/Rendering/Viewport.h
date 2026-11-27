//
// Created by Nikolay Kanchevski on 28.10.25.
//

#pragma once

#include "../../../SierraEngine/src/Rendering/Renderer.h"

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
        // Makes sure the render target is of the given size, (re)creating it if not, which must be done before the image is drawn (with GetImageID()) within the frame, so that the
        // image drawn is the one rendered to later in it (returns whether the viewport has a render target to draw)
        [[nodiscard]] bool Resize(const DrawFrame& drawFrame, uint32 width, uint32 height);

        // Draws the scene into the image of the viewport
        void Render(const DrawFrame& drawFrame, const Scene& scene);

        // Stops the viewport from being rendered until it is resized again, while keeping its render target, so that showing it at its previous size recreates nothing
        void Hide() noexcept;

        // NOTE: Destroying the render target needs a draw frame, which is not available when the viewport is destroyed, so, unless this is called beforehand (as Editor::DestroyViewport()
        // does), the renderer frees it once it is itself destroyed
        void DestroyRenderTarget(const DrawFrame& drawFrame);

        /* --- SETTER METHODS --- */
        void SetRenderer(const DrawFrame& drawFrame, const std::shared_ptr<Renderer>& renderer);
        void SetDebugView(RenderDebugView debugView) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsHidden() const noexcept { return width == 0 || height == 0; }

        [[nodiscard]] uint32 GetWidth() const noexcept { return width; }
        [[nodiscard]] uint32 GetHeight() const noexcept { return height; }
        [[nodiscard]] Sierra::SampledImageID GetImageID() const noexcept;

        [[nodiscard]] Renderer& GetRenderer() const noexcept { return *renderer; }
        [[nodiscard]] RenderTargetID GetRenderTarget() const noexcept { return renderTarget; }
        [[nodiscard]] RenderDebugView GetDebugView() const noexcept { return debugView; }

        [[nodiscard]] Camera& GetCamera() noexcept { return camera; }
        [[nodiscard]] const Camera& GetCamera() const noexcept { return camera; }

        [[nodiscard]] Transform& GetTransform() noexcept { return transform; }
        [[nodiscard]] const Transform& GetTransform() const noexcept { return transform; }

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

        Camera camera = { };
        Transform transform = { };

        uint32 width = 0;
        uint32 height = 0;

    };

}
