//
// Created by Nikolay Kanchevski on 12.1.26.
//

#include "EarlyDepthTask.h"

#include <SierraEngine/src/Rendering/Objects/RenderScene.h>

#include "Shaders/EarlyDepth.slang"

namespace SierraEngine
{

    namespace
    {
        constexpr Sierra::ImageFormat PREFERRED_DEPTH_FORMAT = Sierra::ImageFormat::D32_Float;
    }

    /* --- CONSTRUCTORS --- */

    EarlyDepthTask::EarlyDepthTask(const EarlyDepthTaskCreateInfo& createInfo)
        : vertexShader(&createInfo.vertexShader)
    {

    }

    /* --- POLLING METHODS --- */

    void EarlyDepthTask::Setup(RenderGraphLayout& layout, RenderGraphResourceBlackboard& blackboard)
    {
        const RenderGraphDraws* const foundDraws = blackboard.Find<RenderGraphDraws>();
        APP_THROW_IF(foundDraws == nullptr, Sierra::InvalidOperationError("Cannot set up early depth task, as no [RenderGraphDraws] has been set"));

        draws = foundDraws->buffer;
        const RenderGraphImage depth = layout.AddImage({ .name = "Early Depth", .format = PREFERRED_DEPTH_FORMAT });

        pass = layout.AddPass({
            .name = "Early Depth",
            .depth = RenderGraphPassDepthInfo {
                .image = depth,
                .writes = true
            },
            .indirectBuffers = {{ draws }},
            .RecordCallback = [this](const RenderGraphPassRecordInfo& recordInfo) -> void { Record(recordInfo); }
        });

        blackboard.Add<RenderGraphDepth>({ .image = depth });
    }

    void EarlyDepthTask::Build(const Sierra::Device& device, const RenderGraph& graph)
    {
        APP_THROW_IF(device.CreateGraphicsPipeline({
            .name = "Early Depth Pipeline",
            .vertexInputs = {{ Sierra::VertexInput::Position_3D }},
            .vertexInputPadding = {{ Sierra::VertexInput::Normal_3D, Sierra::VertexInput::UV, Sierra::VertexInput::Tangent }},
            .vertexShader = *vertexShader,
            .pushConstantMemorySize = sizeof(EarlyDepthPushConstant),
            .templateRenderPass = graph.GetRenderPass(pass),
            .subpassIndex = graph.GetSubpass(pass),
            .cullMode = Sierra::CullMode::Back
        }, pipeline) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError("Could not create Early Depth Pipeline"));
    }

    /* --- PRIVATE METHODS --- */

    void EarlyDepthTask::Record(const RenderGraphPassRecordInfo& context) const
    {
        Sierra::CommandBuffer& commandBuffer = context.commandBuffer;
        commandBuffer.BindPipeline(*pipeline);

        const RenderSceneView* const foundRenderSceneView = context.blackboard.Find<RenderSceneView>();
        APP_THROW_IF(foundRenderSceneView == nullptr, Sierra::InvalidOperationError("Cannot record pass of early depth task, as no [RenderSceneView] has been set"));

        const RenderSceneView& view = *foundRenderSceneView;
        const RenderScene& renderScene = view.renderScene;

        const EarlyDepthPushConstant pushConstant
        {
            .scene = renderScene.GetSceneBuffer(),
            .viewIndex = view.viewIndex
        };
        commandBuffer.PushConstantsAs(pushConstant);

        // Culled draws keep their place with no instances, so there are as many as the scene has, and each draw's first instance is the index of its mesh, which shaders read it at
        if (renderScene.GetDrawCount() > 0) commandBuffer.DrawIndexedIndirect(context.target.GetBuffer(draws), 0, renderScene.GetDrawCount());
    }

}
