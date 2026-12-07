//
// Created by Nikolay Kanchevski on 28.10.25.
//

#include "Viewport.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    Viewport::Viewport(const ViewportCreateInfo& createInfo)
        : renderer(createInfo.renderer)
    {
        // NOTE: Render target is only created once resized, as that is when both a draw frame, and the size of the viewport, are known
    }

    /* --- POLLING METHODS --- */

    bool Viewport::Resize(const CommandFrame& commandFrame, const Sierra::Dimensions2D givenDimensions)
    {
        dimensions = givenDimensions;

        if (IsHidden())
            return false;

        if (const Sierra::Image* outputImage = GetOutputImage(); outputImage != nullptr && outputImage->GetDimensions() == dimensions)
            return true;

        // Render targets cannot be resized, so one of the new size replaces the current one, which (along with the index it is drawn through) is only freed once frames in flight are done with it
        DestroyRenderTarget(commandFrame);

        RenderTargetID createdRenderTarget = { };
        if (!renderer->CreateRenderTarget(commandFrame, dimensions, createdRenderTarget)) return false;

        renderTarget = createdRenderTarget;
        return true;
    }

    void Viewport::Render(const CommandFrame& commandFrame, DrawScene& drawScene)
    {
        if (IsHidden() || GetOutputImage() == nullptr) return;
        renderer->Render(commandFrame, *renderTarget, { .drawScene = drawScene, .camera = editorCamera.camera, .eye = editorCamera.eye });
    }

    void Viewport::Hide() noexcept
    {
        dimensions = { };
    }

    void Viewport::DestroyRenderTarget(const CommandFrame& commandFrame)
    {
        if (!renderTarget.has_value()) return;

        renderer->DestroyRenderTarget(commandFrame, *renderTarget);
        renderTarget = std::nullopt;
    }

    /* --- SETTER METHODS --- */

    void Viewport::SetRenderer(const CommandFrame& commandFrame, const std::shared_ptr<SceneRenderer>& givenRenderer)
    {
        // Render target of the new renderer is created next time the viewport is resized
        DestroyRenderTarget(commandFrame);
        renderer = givenRenderer;
    }

    /* --- GETTER METHODS --- */

    std::optional<Sierra::SampledImageID> Viewport::GetImageID() const noexcept
    {
        const Sierra::Image* outputImage = GetOutputImage();
        return outputImage != nullptr ? outputImage->GetSampledID() : std::nullopt;
    }

    /* --- PRIVATE METHODS --- */

    const Sierra::Image* Viewport::GetOutputImage() const noexcept
    {
        return renderTarget.has_value() ? renderer->GetRenderTargetOutput(*renderTarget) : nullptr;
    }

}
