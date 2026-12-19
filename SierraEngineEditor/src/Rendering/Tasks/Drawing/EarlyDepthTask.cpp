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
            u32 sceneStorageBufferID = 0;
            u32 viewIndex = 0;
            u32 meshIndex = 0;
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
        APP_THROW_IF(device.CreateGraphicsPipeline({
            .name = "Early Depth Pipeline",
            .vertexInputs = {{ Sierra::VertexInput::Position_3D }},
            .vertexInputPadding = {{ Sierra::VertexInput::Normal_3D, Sierra::VertexInput::UV }},
            .vertexShader = *vertexShader,
            .pushConstantMemorySize = sizeof(PushConstant),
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

        const DrawSceneView* const foundDrawSceneView = context.blackboard.Find<DrawSceneView>();
        APP_THROW_IF(foundDrawSceneView == nullptr, Sierra::InvalidOperationError("Cannot record pass of early depth task, as no [DrawSceneView] has been set"));

        const DrawSceneView& view = *foundDrawSceneView;
        const DrawScene& drawScene = view.drawScene;

        const std::span<const MeshView> meshes = drawScene.GetMeshes();
        for (u32 i = 0; i < meshes.size(); i++)
        {
            const MeshView& mesh = meshes[i];
            if (mesh.indexCount == 0) continue;

            const PushConstant pushConstant
            {
                .sceneStorageBufferID = drawScene.GetStorageBufferID().GetValue(),
                .viewIndex = view.viewIndex,
                .meshIndex = i
            };
            commandBuffer.PushConstantsAs(pushConstant);
            commandBuffer.DrawIndexed(mesh.indexCount, mesh.indexOffset, mesh.vertexOffset);
        }
    }

}
