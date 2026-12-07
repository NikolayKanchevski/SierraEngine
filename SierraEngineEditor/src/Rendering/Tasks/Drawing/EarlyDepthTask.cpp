//
// Created by Nikolay Kanchevski on 12.1.26.
//

#include "EarlyDepthTask.h"

#include <SierraEngine/src/Rendering/Objects/DrawScene.h>

namespace SierraEngine
{

    namespace
    {
        constexpr Sierra::ImageFormat PREFERRED_DEPTH_FORMAT = Sierra::ImageFormat::D32_Float;

        struct alignas(16) PushConstant
        {
            uint32 sceneUniformBufferID = 0;
            uint32 viewIndex = 0;
            uint32 meshIndex = 0;
        };
    }

    /* --- CONSTRUCTORS --- */

    EarlyDepthTask::EarlyDepthTask(const EarlyDepthTaskCreateInfo& createInfo)
        : vertexShader(&createInfo.vertexShader)
    {

    }

    /* --- POLLING METHODS --- */

    void EarlyDepthTask::Setup(RenderGraphLayout& layout, RenderGraphResourceBlackboard& blackboard)
    {
        const RenderGraphImage depth = layout.AddImage({ .name = "Early Depth", .format = PREFERRED_DEPTH_FORMAT });

        pass = layout.AddPass({
            .name = "Early Depth",
            .depth = RenderGraphPassDepthInfo {
                .image = depth,
                .writes = true
            },
            .RecordCallback = [this](const RenderGraphPassRecordInfo& recordInfo) -> void { Record(recordInfo); }
        });

        blackboard.Add<RenderGraphDepth>({ .image = depth });
    }

    void EarlyDepthTask::Build(const Sierra::Device& device, const RenderGraph& graph)
    {
        pipeline = device.CreateGraphicsPipeline({
            .name = "Early Depth Pipeline",
            .vertexInputs = {{ Sierra::VertexInput::Position_3D, Sierra::VertexInput::Normal_3D, Sierra::VertexInput::UV }},
            .vertexShader = *vertexShader,
            .pushConstantMemorySize = sizeof(PushConstant),
            .templateRenderPass = graph.GetRenderPass(pass),
            .subpassIndex = graph.GetSubpass(pass),
            .cullMode = Sierra::CullMode::None
        });
    }

    /* --- PRIVATE METHODS --- */

    void EarlyDepthTask::Record(const RenderGraphPassRecordInfo& context) const
    {
        Sierra::CommandBuffer& commandBuffer = context.commandBuffer;
        commandBuffer.BindPipeline(*pipeline);

        const DrawSceneView& view = context.blackboard.Get<DrawSceneView>();
        const DrawScene& drawScene = view.drawScene;

        const std::span<const MeshView> meshes = drawScene.GetMeshes();
        for (uint32 i = 0; i < meshes.size(); i++)
        {
            const MeshView& mesh = meshes[i];
            if (mesh.indexCount == 0) continue;

            const PushConstant pushConstant
            {
                .sceneUniformBufferID = drawScene.GetUniformBufferID().GetValue(),
                .viewIndex = view.viewIndex,
                .meshIndex = i
            };
            commandBuffer.PushConstantsAs(pushConstant);
            commandBuffer.DrawIndexed(mesh.indexCount, mesh.indexOffset, mesh.vertexOffset);
        }
    }

}
