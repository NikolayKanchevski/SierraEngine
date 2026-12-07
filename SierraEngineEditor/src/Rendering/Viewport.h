//
// Created by Nikolay Kanchevski on 28.10.25.
//

#pragma once

#include "Renderers/SceneRenderer.h"
#include "EditorCamera.h"

namespace SierraEngine
{

    struct ViewportCreateInfo
    {
        const std::shared_ptr<SceneRenderer>& renderer;
    };

    class Viewport final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit Viewport(const ViewportCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        [[nodiscard]] bool Resize(const CommandFrame& commandFrame, Sierra::Dimensions2D dimensions);
        void Render(const CommandFrame& commandFrame, DrawScene& drawScene);

        void Hide() noexcept;

        void DestroyRenderTarget(const CommandFrame& commandFrame);

        /* --- SETTER METHODS --- */
        void SetRenderer(const CommandFrame& commandFrame, const std::shared_ptr<SceneRenderer>& renderer);

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsHidden() const noexcept { return dimensions.width == 0 || dimensions.height == 0; }

        [[nodiscard]] uint32 GetWidth() const noexcept { return dimensions.width; }
        [[nodiscard]] uint32 GetHeight() const noexcept { return dimensions.height; }
        [[nodiscard]] std::optional<Sierra::SampledImageID> GetImageID() const noexcept;

        [[nodiscard]] SceneRenderer& GetRenderer() const noexcept { return *renderer; }
        [[nodiscard]] std::optional<RenderTargetID> GetRenderTarget() const noexcept { return renderTarget; }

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
        std::optional<RenderTargetID> renderTarget = std::nullopt;
        std::shared_ptr<SceneRenderer> renderer = nullptr;

        EditorCamera editorCamera = { };
        Sierra::Dimensions2D dimensions = { };

        [[nodiscard]] const Sierra::Image* GetOutputImage() const noexcept;

    };

}
