//
// Created by Nikolay Kanchevski on 12.3.26.
//

#include "FXAATask.h"

namespace SierraEngine
{

    namespace
    {
        struct PushConstant
        {
            Sierra::SampledImageID imageID = { };
            Sierra::SamplerID samplerID = { };
            FXAAQuality quality = { };
        };
    }

    /* --- CONSTRUCTORS --- */

    FXAATask::FXAATask(const FXAATaskCreateInfo& createInfo)
        : vertexShader(&createInfo.vertexShader), fragmentShader(&createInfo.fragmentShader), quality(createInfo.quality)
    {

    }

    /* --- POLLING METHODS --- */

    void FXAATask::Setup(RenderGraphLayout& layout, RenderGraphResourceBlackboard& blackboard)
    {
        const RenderGraphDisplayColor* const foundDisplayColor = blackboard.Find<RenderGraphDisplayColor>();
        APP_THROW_IF(foundDisplayColor == nullptr, Sierra::InvalidOperationError("Cannot set up FXAA task, as no [RenderGraphDisplayColor] has been set"));

        input = foundDisplayColor->image;
        const RenderGraphImage output = layout.AddImage({ .name = "Anti-Aliased (FXAA) Color", .format = RenderGraph::PREFERRED_DISPLAY_COLOR_IMAGE_FORMAT });

        pass = layout.AddPass({
            .name = "FXAA",
            .samples = {{ input }},
            .outputs = {{ output }},
            .RecordCallback = [this](const RenderGraphPassRecordInfo& recordInfo) -> void { Record(recordInfo); }
        });

        blackboard.Add<RenderGraphDisplayColor>({ .image = output });
    }

    void FXAATask::Build(const Sierra::Device& device, const RenderGraph& graph)
    {
        // Neighbors past the borders of the image repeat its edge, so the borders are not mistaken for edges
        APP_THROW_IF(device.CreateSampler({
            .name = "Anti-Alias (FXAA) Sampler",
            .magFilter = Sierra::SamplerFilter::Linear,
            .minFilter = Sierra::SamplerFilter::Linear,
            .addressMode = Sierra::SamplerAddressMode::ClampToEdge
        }, sampler) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError("Could not create sampler [Anti-Alias (FXAA) Sampler]"));

        APP_THROW_IF(device.CreateGraphicsPipeline({
            .name = "Anti-Alias (FXAA) Pipeline",
            .vertexShader = *vertexShader,
            .fragmentShader = fragmentShader,
            .pushConstantMemorySize = sizeof(PushConstant),
            .templateRenderPass = graph.GetRenderPass(pass),
            .subpassIndex = graph.GetSubpass(pass)
        }, pipeline) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError("Could not create Anti-Alias (FXAA) Pipeline"));
    }

    void FXAATask::Record(const RenderGraphPassRecordInfo& recordInfo) const
    {
        Sierra::CommandBuffer& commandBuffer = recordInfo.commandBuffer;
        commandBuffer.BindPipeline(*pipeline);

        const PushConstant pushConstant
        {
            .imageID = *recordInfo.target.GetImage(input).GetSampledID(),
            .samplerID = sampler->GetID(),
            .quality = quality
        };

        commandBuffer.PushConstantsAs(pushConstant);
        commandBuffer.Draw(FULLSCREEN_TRIANGLE_VERTEX_COUNT, 0);
    }

    /* --- SETTER METHODS --- */

    void FXAATask::SetQuality(const FXAAQuality givenQuality)
    {
        quality = givenQuality;
    }

}