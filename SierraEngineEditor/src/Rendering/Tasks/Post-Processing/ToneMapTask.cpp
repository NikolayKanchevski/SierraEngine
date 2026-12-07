//
// Created by Nikolay Kanchevski on 12.2.26.
//

#include "ToneMapTask.h"

namespace SierraEngine
{

    namespace
    {
        constexpr Sierra::ImageFormat PREFERRED_DISPLAY_COLOR_LUMINANCE_IMAGE_FORMAT = Sierra::ImageFormat::R8G8B8A8_UNorm;

        struct alignas(16) PushConstant
        {
            float32 exposure = 1.0f;
        };
    }

    /* --- CONSTRUCTORS --- */

    ToneMapTask::ToneMapTask(const ToneMapTaskCreateInfo& createInfo)
        : vertexShader(&createInfo.vertexShader), fragmentShader(&createInfo.fragmentShader)
    {

    }

    /* --- POLLING METHODS --- */

    void ToneMapTask::Setup(RenderGraphLayout& layout, RenderGraphResourceBlackboard& blackboard)
    {
        const RenderGraphImage sceneColor = blackboard.Get<RenderGraphColor>().image;
        const RenderGraphImage displayColorLuminance = layout.AddImage({ .name = "Display Color (RGB) + Luminance (A)", .format = PREFERRED_DISPLAY_COLOR_LUMINANCE_IMAGE_FORMAT });

        // Only the current pixel of the scene color is read, so the pass can become a subpass of the one that wrote it
        pass = layout.AddPass({
            .name = "Tone Map",
            .inputs = {{ sceneColor }},
            .outputs = {{ displayColorLuminance }},
            .RecordCallback = [this](const RenderGraphPassRecordInfo& context) -> void { Record(context); }
        });

        blackboard.Add<RenderGraphDisplayColor>({ .image = displayColorLuminance });
    }

    void ToneMapTask::Build(const Sierra::Device& device, const RenderGraph& graph)
    {
        pipeline = device.CreateGraphicsPipeline({
            .name = "Tone Map Pipeline",
            .vertexShader = *vertexShader,
            .fragmentShader = fragmentShader,
            .pushConstantMemorySize = sizeof(PushConstant),
            .templateRenderPass = graph.GetRenderPass(pass),
            .subpassIndex = graph.GetSubpass(pass)
        });
    }

    /* --- SETTER METHODS --- */

    void ToneMapTask::SetExposure(const float32 givenExposure) noexcept
    {
        exposure = givenExposure;
    }

    /* --- PRIVATE METHODS --- */

    void ToneMapTask::Record(const RenderGraphPassRecordInfo& recordInfo) const
    {
        Sierra::CommandBuffer& commandBuffer = recordInfo.commandBuffer;
        commandBuffer.BindPipeline(*pipeline);

        const PushConstant pushConstant
        {
            .exposure = exposure
        };
        commandBuffer.PushConstantsAs(pushConstant);
        commandBuffer.Draw(FULLSCREEN_TRIANGLE_VERTEX_COUNT, 0);
    }

}
