//
// Created by Nikolay Kanchevski on 12.2.26.
//

#include "RenderGraphRenderer.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    RenderGraphRenderer::RenderGraphRenderer(const GraphRendererCreateInfo& createInfo)
        : name(createInfo.name), tasks(createInfo.tasks.begin(), createInfo.tasks.end())
    {
        APP_THROW_IF(tasks.empty(), Sierra::InvalidValueError(SR_FORMAT("Cannot create graph renderer [{0}], as specified tasks must not be empty", name)));
        APP_THROW_IF(std::ranges::find(tasks, nullptr) != tasks.end(), Sierra::InvalidValueError(SR_FORMAT("Cannot create graph renderer [{0}], as specified tasks must not be null", name)));

        // Let tasks declare their images and passes in order, handing each other images through the blackboard
        RenderGraphLayout layout = { };
        for (const std::shared_ptr<GraphicsTask>& task : tasks) task->Setup(layout, blackboard);

        // Output whichever display color the last task to produce one left
        const RenderGraphDisplayColor* displayColor = blackboard.Find<RenderGraphDisplayColor>();
        APP_THROW_IF(displayColor == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot create graph renderer [{0}], as none of its tasks produce a display color", name)));
        layout.SetOutput(displayColor->image);

        graph.emplace(RenderGraphCreateInfo { .name = name, .device = createInfo.device, .layout = layout });
        for (const std::shared_ptr<GraphicsTask>& task : tasks) task->Build(createInfo.device, *graph);
    }

    /* --- POLLING METHODS --- */

    bool RenderGraphRenderer::CreateRenderTarget(const CommandFrame& commandFrame, const Sierra::Dimensions2D dimensions, RenderTargetID& outID)
    {
        if (dimensions.width == 0 || dimensions.height == 0)
        {
            APP_WARNING("Cannot create render target of renderer [{0}], as its dimensions [{1}x{2}] must not be zero", name, dimensions.width, dimensions.height);
            return false;
        }

        static_cast<void>(renderTargets.AddItem(outID, graph->CreateTarget(commandFrame.device, dimensions)));
        return true;
    }

    bool RenderGraphRenderer::DestroyRenderTarget(const CommandFrame& commandFrame, const RenderTargetID ID)
    {
        RenderGraphTarget* renderTarget = renderTargets.GetItem(ID);
        if (renderTarget == nullptr) return false;

        renderTarget->Destroy(commandFrame.destructionScheduler);
        return renderTargets.RemoveItem(ID);
    }

    void RenderGraphRenderer::Render(const CommandFrame& commandFrame, const RenderTargetID ID)
    {
        RenderGraphTarget* renderTarget = renderTargets.GetItem(ID);
        if (renderTarget == nullptr)
        {
            APP_WARNING("Cannot render with renderer [{0}], as render target [{1}] does not exist", name, ID.GetValue());
            return;
        }

        // Renderers, which do not override this, have nothing to hand their tasks
        graph->Execute(commandFrame.commandBuffer, *renderTarget, RenderGraphExecutionBlackboard());
    }

    /* --- GETTER METHODS --- */

    const Sierra::Image* RenderGraphRenderer::GetRenderTargetOutput(const RenderTargetID ID) const noexcept
    {
        const RenderGraphTarget* renderTarget = renderTargets.GetItem(ID);
        if (renderTarget == nullptr) return nullptr;

        return &renderTarget->GetImage(graph->GetOutput());
    }

}
