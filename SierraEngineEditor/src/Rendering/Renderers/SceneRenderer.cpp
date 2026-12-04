//
// Created by Nikolay Kanchevski on 11.25.26.
//

#include "SceneRenderer.h"

#include "../Tasks/DeferredRenderTask.h"
#include "../Tasks/EarlyDepthTask.h"
#include "../Tasks/FXAATask.h"
#include "../Tasks/ToneMapTask.h"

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

    void SceneRenderer::Render(const DrawFrame& drawFrame, const RenderTargetID renderTarget, const SceneRendererRenderInfo& renderInfo)
    {
        RenderGraphTarget* const target = GetRenderTarget(renderTarget);
        if (target == nullptr)
        {
            APP_WARNING("Cannot render with renderer [{0}], as render target [{1}] does not exist", GetName(), renderTarget.GetValue());
            return;
        }

        // Add view of camera, which tasks then draw the scene from
        uint32 viewIndex = 0;
        if (!renderInfo.renderScene.AddView(renderInfo.camera, renderInfo.eye, target->GetDimensions(), viewIndex))
        {
            APP_WARNING("Cannot render with renderer [{0}], as no more views can be added to the render scene", GetName());
            return;
        }

        renderInfo.renderScene.GetArenaAllocator().Bind(drawFrame);

        // Tasks read the view from the blackboard, which only points to it, so it lives here until the graph is done executing
        const RenderSceneView view
        {
            .renderScene = renderInfo.renderScene,
            .viewIndex = viewIndex
        };

        RenderGraphExecutionBlackboard blackboard = { };
        blackboard.Set(view);

        GetGraph().Execute(drawFrame.commandBuffer, *target, blackboard);
    }

    /* --- PRIVATE METHODS --- */

    void SceneRenderer::Render(const DrawFrame&, const RenderTargetID renderTarget)
    {
        APP_WARNING("Cannot render to render target [{0}] with renderer [{1}], as it needs a scene and camera to render", renderTarget.GetValue(), GetName());
    }

}
