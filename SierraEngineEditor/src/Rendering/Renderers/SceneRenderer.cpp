//
// Created by Nikolay Kanchevski on 25.11.26.
//

#include "SceneRenderer.h"

#include "../Tasks/Culling/FrustumCullTask.h"
#include "../Tasks/Drawing/EarlyDepthTask.h"
#include "../Tasks/Drawing/DeferredRenderTask.h"
#include "../Tasks/Post-Processing/ToneMapTask.h"
#include "../Tasks/Anti-Aliasing/FXAATask.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    SceneRenderer::SceneRenderer(const SceneRendererCreateInfo& createInfo)
        : RenderGraphRenderer({
            .name = "Scene Renderer",
            .device = createInfo.device,
            .tasks = {{
                std::make_shared<FrustumCullTask>(FrustumCullTaskCreateInfo { .computeShader = createInfo.frustumCullShader }),
                std::make_shared<EarlyDepthTask>(EarlyDepthTaskCreateInfo { .vertexShader = createInfo.earlyDepthVertexShader }),
                std::make_shared<DeferredRenderTask>(DeferredRenderTaskCreateInfo { .geometryVertexShader = createInfo.geometryVertexShader, .geometryFragmentShader = createInfo.geometryFragmentShader, .lightingVertexShader = createInfo.fullscreenTriangleVertexShader, .lightingFragmentShader = createInfo.lightingFragmentShader }),
                std::make_shared<ToneMapTask>(ToneMapTaskCreateInfo { .vertexShader = createInfo.fullscreenTriangleVertexShader, .fragmentShader = createInfo.toneMapFragmentShader }),
                std::make_shared<FXAATask>(FXAATaskCreateInfo { .vertexShader = createInfo.fullscreenTriangleVertexShader, .fragmentShader = createInfo.fxaaFragmentShader })
            }}
        }),
        renderScene(createInfo.renderScene)
    {

    }

    /* --- POLLING METHODS --- */

    void SceneRenderer::Render(const CommandFrame& commandFrame, const RenderTargetID renderTarget, const SceneRendererRenderInfo& renderInfo)
    {
        RenderGraphTarget* const target = GetRenderTarget(renderTarget);
        if (target == nullptr)
        {
            APP_WARNING("Cannot render with renderer [{0}], as render target [{1}] does not exist", GetName(), std::to_underlying(renderTarget));
            return;
        }

        // Tasks read the view from the blackboard, which only points to it, so it lives here until the graph is done executing
        const std::optional<RenderSceneView> view = renderScene.AddView(renderInfo.camera, renderInfo.eye, target->GetDimensions());
        if (!view.has_value()) return;

        renderScene.GetArenaAllocator().Bind(commandFrame);

        RenderGraphExecutionBlackboard executionBlackboard = { };
        executionBlackboard.Set(*view);

        GetGraph().Execute(commandFrame, *target, executionBlackboard);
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
        APP_WARNING("Cannot render to render target [{0}] with renderer [{1}], as it needs a camera to render", std::to_underlying(renderTarget), GetName());
    }

}
