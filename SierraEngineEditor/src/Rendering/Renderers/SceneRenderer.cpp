//
// Created by Nikolay Kanchevski on 25.11.26.
//

#include "SceneRenderer.h"

#include "../Tasks/Drawing/DeferredRenderTask.h"
#include "../Tasks/Drawing/EarlyDepthTask.h"
#include "../Tasks/Anti-Aliasing/FXAATask.h"
#include "../Tasks/Post-Processing/ToneMapTask.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    SceneRenderer::SceneRenderer(const SceneRendererCreateInfo& createInfo)
        : RenderGraphRenderer({
            .name = "Scene Renderer",
            .device = createInfo.device,
            .tasks = {{
                std::make_shared<EarlyDepthTask>(EarlyDepthTaskCreateInfo { .vertexShader = createInfo.earlyDepthVertexShader }),
                std::make_shared<DeferredRenderTask>(DeferredRenderTaskCreateInfo { .geometryVertexShader = createInfo.geometryVertexShader, .geometryFragmentShader = createInfo.geometryFragmentShader, .lightingVertexShader = createInfo.fullscreenTriangleVertexShader, .lightingFragmentShader = createInfo.lightingFragmentShader }),
                std::make_shared<ToneMapTask>(ToneMapTaskCreateInfo { .vertexShader = createInfo.fullscreenTriangleVertexShader, .fragmentShader = createInfo.toneMapFragmentShader }),
                std::make_shared<FXAATask>(FXAATaskCreateInfo { .vertexShader = createInfo.fullscreenTriangleVertexShader, .fragmentShader = createInfo.fxaaFragmentShader })
            }}
        })
    {

    }

    /* --- POLLING METHODS --- */

    void SceneRenderer::Render(const CommandFrame& commandFrame, const RenderTargetID renderTarget, const SceneRendererRenderInfo& renderInfo)
    {
        RenderGraphTarget* const target = GetRenderTarget(renderTarget);
        if (target == nullptr)
        {
            APP_WARNING("Cannot render with renderer [{0}], as render target [{1}] does not exist", GetName(), renderTarget.GetValue());
            return;
        }

        // Add view of camera, which tasks then draw the scene from
        const std::optional<u32> viewIndex = renderInfo.drawScene.AddView(renderInfo.camera, renderInfo.eye, target->GetDimensions());
        if (!viewIndex.has_value())
        {
            APP_WARNING("Cannot render with renderer [{0}], as no more views can be added to the draw scene", GetName());
            return;
        }

        renderInfo.drawScene.GetArenaAllocator().Bind(commandFrame);

        // Tasks read the view from the blackboard, which only points to it, so it lives here until the graph is done executing
        const DrawSceneView view
        {
            .drawScene = renderInfo.drawScene,
            .viewIndex = *viewIndex
        };

        RenderGraphExecutionBlackboard executionBlackboard = { };
        executionBlackboard.Set(view);

        GetGraph().Execute(commandFrame.commandBuffer, *target, executionBlackboard);
    }

    /* --- GETTER METHODS --- */

    const Sierra::Image* SceneRenderer::GetRenderTargetEntityIDs(const RenderTargetID ID) const
    {
        const RenderGraphTarget* target = GetRenderTarget(ID);
        const RenderGraphEntityIDs* entityIDs = GetBlackboard().Find<RenderGraphEntityIDs>();
        if (target == nullptr || entityIDs == nullptr) return nullptr;

        return &target->GetImage(entityIDs->image);
    }

    /* --- PRIVATE METHODS --- */

    void SceneRenderer::Render(const CommandFrame&, const RenderTargetID renderTarget)
    {
        APP_WARNING("Cannot render to render target [{0}] with renderer [{1}], as it needs a scene and camera to render", renderTarget.GetValue(), GetName());
    }

}
