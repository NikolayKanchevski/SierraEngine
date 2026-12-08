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

        void Hide();

        void DestroyRenderTarget(const CommandFrame& commandFrame);

        /* --- SETTER METHODS --- */
        void SetRenderer(const CommandFrame& commandFrame, const std::shared_ptr<SceneRenderer>& renderer);

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsHidden() const { return dimensions.width == 0 || dimensions.height == 0; }

        [[nodiscard]] u32 GetWidth() const { return dimensions.width; }
        [[nodiscard]] u32 GetHeight() const { return dimensions.height; }
        [[nodiscard]] std::optional<Sierra::SampledImageID> GetImageID() const;

        [[nodiscard]] SceneRenderer& GetRenderer() const { return *renderer; }
        [[nodiscard]] std::optional<RenderTargetID> GetRenderTarget() const { return renderTarget; }

        [[nodiscard]] auto& GetEditorCamera(this auto& self) { return self.editorCamera; }

    private:
        std::optional<RenderTargetID> renderTarget = std::nullopt;
        std::shared_ptr<SceneRenderer> renderer = nullptr;

        EditorCamera editorCamera = { };
        Sierra::Dimensions2D dimensions = { };

        [[nodiscard]] const Sierra::Image* GetOutputImage() const;

    };

}
