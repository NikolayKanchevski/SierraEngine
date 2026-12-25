//
// Created by Nikolay Kanchevski on 25.12.26.
//

#include "FrustumCullTask.h"

#include <SierraEngine/src/Rendering/Objects/RenderScene.h>

#include "Shaders/FrustumCull.slang"

namespace SierraEngine
{

    namespace
    {
        constexpr u32 MINIMUM_DRAW_CAPACITY = 256;
    }

    /* --- CONSTRUCTORS --- */

    FrustumCullTask::FrustumCullTask(const FrustumCullTaskCreateInfo& createInfo)
        : computeShader(&createInfo.computeShader)
    {

    }

    /* --- POLLING METHODS --- */

    void FrustumCullTask::Setup(RenderGraphLayout& layout, RenderGraphResourceBlackboard& blackboard)
    {
        draws = layout.AddBuffer({
            .name = "Visible Draws",
            .GetMemorySize = [](const RenderGraphExecutionBlackboard& executionBlackboard) -> u64
            {
                const RenderSceneView* const view = executionBlackboard.Find<RenderSceneView>();
                APP_THROW_IF(view == nullptr, Sierra::InvalidOperationError("Cannot size visible draws of frustum cull task, as no [RenderSceneView] has been set"));

                // Buffers cannot be empty, so scenes without draws still get room for some
                return static_cast<u64>(glm::max(view->renderScene.GetDrawCount(), MINIMUM_DRAW_CAPACITY)) * sizeof(Sierra::DrawIndexedIndirectCommandData);
            }
        });

        layout.AddComputePass({
            .name = "Frustum Cull",
            .bufferWrites = {{ draws }},
            .RecordCallback = [this](const RenderGraphPassRecordInfo& context) -> void { Record(context); }
        });

        blackboard.Add<RenderGraphDraws>({ .buffer = draws });
    }

    void FrustumCullTask::Build(const Sierra::Device& device, const RenderGraph&)
    {
        APP_THROW_IF(device.CreateComputePipeline({
            .name = "Frustum Cull Pipeline",
            .computeShader = *computeShader,
            .pushConstantMemorySize = sizeof(FrustumCullPushConstant)
        }, pipeline) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError("Could not create Frustum Cull Pipeline"));
    }

    /* --- PRIVATE METHODS --- */

    void FrustumCullTask::Record(const RenderGraphPassRecordInfo& context) const
    {
        const RenderSceneView* const view = context.blackboard.Find<RenderSceneView>();
        APP_THROW_IF(view == nullptr, Sierra::InvalidOperationError("Cannot record pass of frustum cull task, as no [RenderSceneView] has been set"));

        const RenderScene& renderScene = view->renderScene;

        const u32 drawCount = renderScene.GetDrawCount();
        if (drawCount == 0) return;

        Sierra::CommandBuffer& commandBuffer = context.commandBuffer;
        commandBuffer.BindPipeline(*pipeline);

        const FrustumCullPushConstant pushConstant
        {
            .scene = renderScene.GetSceneBuffer(),
            .inputDraws = renderScene.GetDrawBuffer(),
            .outputDraws = context.target.GetBuffer(draws),
            .viewIndex = view->viewIndex,
            .drawCount = drawCount
        };
        commandBuffer.PushConstantsAs(pushConstant);

        commandBuffer.Dispatch({ (drawCount + FRUSTUM_CULL_THREAD_COUNT - 1) / FRUSTUM_CULL_THREAD_COUNT, 1, 1 });
    }

}
