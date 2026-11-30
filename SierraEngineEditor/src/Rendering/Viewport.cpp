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

    bool Viewport::Resize(const DrawFrame& drawFrame, const uint32 givenWidth, const uint32 givenHeight)
    {
        dimensions = { givenWidth, givenHeight };
        if (IsHidden()) return false;

        if (const Sierra::Image* outputImage = renderer->GetRenderTargetOutput(renderTarget); outputImage != nullptr && outputImage->GetDimensions() == dimensions)
            return true;

        // Render targets cannot be resized, so one of the new size replaces the current one, which (along with the index it is drawn through) is only freed once frames in flight are done with it
        DestroyRenderTarget(drawFrame);
        return renderer->CreateRenderTarget(drawFrame, { .dimensions = dimensions }, renderTarget);
    }

    void Viewport::Render(const DrawFrame& drawFrame, const Scene& scene, SceneResources& sceneResources)
    {
        if (IsHidden() || renderer->GetRenderTargetOutput(renderTarget) == nullptr) return;
        renderer->Render(drawFrame, { .renderTarget = renderTarget, .debugView = debugView, .scene = scene, .sceneResources = sceneResources, .camera = editorCamera.camera, .eye = editorCamera.eye });
    }

    void Viewport::Hide() noexcept
    {
        dimensions = { };
    }

    void Viewport::DestroyRenderTarget(const DrawFrame& drawFrame)
    {
        if (!renderTarget.HasValue()) return;

        renderer->DestroyRenderTarget(drawFrame, renderTarget);
        renderTarget = { };
    }

    /* --- SETTER METHODS --- */

    void Viewport::SetRenderer(const DrawFrame& drawFrame, const std::shared_ptr<Renderer>& givenRenderer)
    {
        // Render target of the new renderer is created next time the viewport is resized
        DestroyRenderTarget(drawFrame);
        renderer = givenRenderer;
    }

    void Viewport::SetDebugView(const RenderDebugView givenDebugView) noexcept
    {
        debugView = givenDebugView;
    }

    /* --- GETTER METHODS --- */

    Sierra::SampledImageID Viewport::GetImageID() const noexcept
    {
        const Sierra::Image* outputImage = renderer->GetRenderTargetOutput(renderTarget);
        return outputImage != nullptr ? outputImage->GetSampledID() : Sierra::SampledImageID { };
    }

}
