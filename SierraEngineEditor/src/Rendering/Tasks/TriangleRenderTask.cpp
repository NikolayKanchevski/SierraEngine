//
// Created by Nikolay Kanchevski on 12.3.26.
//

#include "TriangleRenderTask.h"

namespace SierraEngine
{

    namespace
    {
        constexpr Sierra::ImageFormat PREFERRED_COLOR_IMAGE_FORMAT = Sierra::ImageFormat::R8G8B8_UNorm;
        constexpr Sierra::ImageFormat PREFERRED_DEPTH_IMAGE_FORMAT = Sierra::ImageFormat::D16_UNorm;

        // Positions and colors of the triangle's vertices are hardcoded within the shader, so only its three vertices need drawing
        constexpr uint32 TRIANGLE_VERTEX_COUNT = 3;
    }

    /* --- CONSTRUCTORS --- */

    TriangleRenderTask::TriangleRenderTask(const TriangleRenderTaskCreateInfo& createInfo)
        : vertexShader(&createInfo.vertexShader), fragmentShader(&createInfo.fragmentShader)
    {

    }

    /* --- POLLING METHODS --- */

    void TriangleRenderTask::Setup(RenderGraphLayout& layout, RenderGraphResourceBlackboard& blackboard)
    {
        const RenderGraphImage color = layout.AddImage({ .name = "Triangle Color", .format = PREFERRED_COLOR_IMAGE_FORMAT });
        const RenderGraphImage depth = layout.AddImage({ .name = "Triangle Depth", .format = PREFERRED_DEPTH_IMAGE_FORMAT });

        pass = layout.AddPass({
            .name = "Triangle",
            .depth = depth,
            .writesDepth = true,
            .outputs = {{ color }},
            .RecordCallback = [this](const RenderGraphPassRecordInfo& recordInfo) -> void { Record(recordInfo); }
        });

        // Vertex colors are already display-ready, so they skip tone mapping
        blackboard.Add<RenderGraphDepth>({ .depth = depth });
        blackboard.Add<RenderGraphDisplayColor>({ .color = color });
    }

    void TriangleRenderTask::Build(const Sierra::Device& device, const RenderGraph& graph)
    {
        pipeline = device.CreateGraphicsPipeline({
            .name = "Triangle Pipeline",
            .vertexShader = *vertexShader,
            .fragmentShader = fragmentShader,
            .templateRenderPass = graph.GetRenderPass(pass),
            .subpassIndex = graph.GetSubpass(pass)
        });
    }

    /* --- PRIVATE METHODS --- */

    void TriangleRenderTask::Record(const RenderGraphPassRecordInfo& recordInfo) const
    {
        Sierra::CommandBuffer& commandBuffer = recordInfo.commandBuffer;
        commandBuffer.BindPipeline(*pipeline);
        commandBuffer.Draw(TRIANGLE_VERTEX_COUNT, 0);
    }

}
