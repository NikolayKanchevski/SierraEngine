//
// Created by Nikolay Kanchevski on 12.2.26.
//

#include "DeferredRenderTask.h"

#include <SierraEngine/src/Rendering/Objects/RenderScene.h>
#include <SierraEngine/src/Rendering/Shaders/RenderScene.slang>

#include "Shaders/DeferredRender.slang"

namespace SierraEngine
{

    namespace
    {
        constexpr Sierra::ImageFormat PREFERRED_ALBEDO_IMAGE_FORMAT = Sierra::ImageFormat::R8G8B8A8_SRGB;
        constexpr Sierra::ImageFormat PREFERRED_NORMAL_SHININESS_IMAGE_FORMAT = Sierra::ImageFormat::R16G16B16A16_Float;
        constexpr Sierra::ImageFormat PREFERRED_SCENE_COLOR_IMAGE_FORMAT = Sierra::ImageFormat::R16G16B16A16_Float;
        constexpr Sierra::ImageFormat PREFERRED_ENTITY_IDS_IMAGE_FORMAT = Sierra::ImageFormat::R32_UInt;
        constexpr Sierra::ClearValue ENTITY_IDS_IMAGE_CLEAR_VALUE = Sierra::ColorToClearValue(NO_ENTITY_ID);
    }

    /* --- CONSTRUCTORS --- */

    DeferredRenderTask::DeferredRenderTask(const DeferredRenderTaskCreateInfo& createInfo)
        : geometryVertexShader(&createInfo.geometryVertexShader), geometryFragmentShader(&createInfo.geometryFragmentShader), lightingVertexShader(&createInfo.lightingVertexShader), lightingFragmentShader(&createInfo.lightingFragmentShader)
    {

    }

    /* --- POLLING METHODS --- */

    void DeferredRenderTask::Setup(RenderGraphLayout& layout, RenderGraphResourceBlackboard& blackboard)
    {
        const RenderGraphDepth* const foundDepth = blackboard.Find<RenderGraphDepth>();
        APP_THROW_IF(foundDepth == nullptr, Sierra::InvalidOperationError("Cannot set up deferred render task, as no [RenderGraphDepth] has been set"));

        const RenderGraphDraws* const foundDraws = blackboard.Find<RenderGraphDraws>();
        APP_THROW_IF(foundDraws == nullptr, Sierra::InvalidOperationError("Cannot set up deferred render task, as no [RenderGraphDraws] has been set"));

        const RenderGraphImage depth = foundDepth->image;
        draws = foundDraws->buffer;

        const RenderGraphImage entityIDs = layout.AddImage({ .name = "Entity IDs", .format = PREFERRED_ENTITY_IDS_IMAGE_FORMAT, .clearValue = ENTITY_IDS_IMAGE_CLEAR_VALUE });
        const RenderGraphImage albedo = layout.AddImage({ .name = "Albedo", .format = PREFERRED_ALBEDO_IMAGE_FORMAT });
        const RenderGraphImage normalShininess = layout.AddImage({ .name = "Normal (RGB) + Shininess (A)", .format = PREFERRED_NORMAL_SHININESS_IMAGE_FORMAT });
        const RenderGraphImage sceneColor = layout.AddImage({ .name = "Scene Color", .format = PREFERRED_SCENE_COLOR_IMAGE_FORMAT });

        geometryPass = layout.AddPass({
            .name = "Deferred Geometry",
            .depth = RenderGraphPassDepthInfo {
                .image = depth
            },
            .outputs = {{ entityIDs, albedo, normalShininess }},
            .indirectBuffers = {{ draws }},
            .RecordCallback = [this](const RenderGraphPassRecordInfo& context) -> void { RecordGeometry(context); }
        });

        lightingPass = layout.AddPass({
            .name = "Deferred Lighting",
            .inputs = {{ depth, albedo, normalShininess }},
            .outputs = {{ sceneColor }},
            .RecordCallback = [this](const RenderGraphPassRecordInfo& context) -> void { RecordLighting(context); }
        });

        // Keep entity IDs past the graph, so entities under the cursor can be copied out of them and picked
        layout.ExportImage(entityIDs, Sierra::ImageCommandUsage::DeviceRead);

        blackboard.Add<RenderGraphEntityIDs>({ .image = entityIDs });
        blackboard.Add<RenderGraphNormals>({ .image = normalShininess });
        blackboard.Add<RenderGraphColor>({ .image = sceneColor });
    }

    void DeferredRenderTask::Build(const Sierra::Device& device, const RenderGraph& graph)
    {
        APP_THROW_IF(device.CreateGraphicsPipeline({
            .name = "Deferred Geometry Pipeline",
            .vertexInputs = {{ Sierra::VertexInput::Position_3D, Sierra::VertexInput::Normal_3D, Sierra::VertexInput::UV, Sierra::VertexInput::Tangent }},
            .vertexShader = *geometryVertexShader,
            .fragmentShader = geometryFragmentShader,
            .pushConstantMemorySize = sizeof(GeometryPushConstant),
            .templateRenderPass = graph.GetRenderPass(geometryPass),
            .subpassIndex = graph.GetSubpass(geometryPass),
            .cullMode = Sierra::CullMode::Back
        }, geometryPipeline) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError("Could not create Deferred Geometry Pipeline"));

        APP_THROW_IF(device.CreateGraphicsPipeline({
            .name = "Deferred Lighting Pipeline",
            .vertexShader = *lightingVertexShader,
            .fragmentShader = lightingFragmentShader,
            .pushConstantMemorySize = sizeof(LightingPushConstant),
            .templateRenderPass = graph.GetRenderPass(lightingPass),
            .subpassIndex = graph.GetSubpass(lightingPass)
        }, lightingPipeline) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError("Could not create Deferred Lighting Pipeline"));
    }

    /* --- SETTER METHODS --- */

    void DeferredRenderTask::SetAmbientColor(const f32x3 givenAmbientColor)
    {
        ambientColor = givenAmbientColor;
    }

    /* --- PRIVATE METHODS --- */

    void DeferredRenderTask::RecordGeometry(const RenderGraphPassRecordInfo& recordInfo) const
    {
        Sierra::CommandBuffer& commandBuffer = recordInfo.commandBuffer;
        commandBuffer.BindPipeline(*geometryPipeline);

        const RenderSceneView* const foundRenderSceneView = recordInfo.blackboard.Find<RenderSceneView>();
        APP_THROW_IF(foundRenderSceneView == nullptr, Sierra::InvalidOperationError("Cannot record geometry pass of deferred render task, as no [RenderSceneView] has been set"));

        const RenderSceneView& view = *foundRenderSceneView;
        const RenderScene& renderScene = view.renderScene;

        const GeometryPushConstant pushConstant
        {
            .scene = renderScene.GetSceneBuffer(),
            .viewIndex = view.viewIndex
        };
        commandBuffer.PushConstantsAs(pushConstant);

        // Culled draws keep their place with no instances, so there are as many as the scene has, and each draw's first instance is the index of its mesh, which shaders read it at
        if (renderScene.GetDrawCount() > 0) commandBuffer.DrawIndexedIndirect(recordInfo.target.GetBuffer(draws), 0, renderScene.GetDrawCount());
    }

    void DeferredRenderTask::RecordLighting(const RenderGraphPassRecordInfo& context) const
    {
        Sierra::CommandBuffer& commandBuffer = context.commandBuffer;
        commandBuffer.BindPipeline(*lightingPipeline);

        const RenderSceneView* const foundRenderSceneView = context.blackboard.Find<RenderSceneView>();
        APP_THROW_IF(foundRenderSceneView == nullptr, Sierra::InvalidOperationError("Cannot record lighting pass of deferred render task, as no [RenderSceneView] has been set"));

        const RenderSceneView& view = *foundRenderSceneView;
        const LightingPushConstant pushConstant
        {
            .scene = view.renderScene.GetSceneBuffer(),
            .viewIndex = view.viewIndex,
            .ambientColor = ambientColor
        };
        commandBuffer.PushConstantsAs(pushConstant);
        commandBuffer.Draw(FULLSCREEN_TRIANGLE_VERTEX_COUNT, 0);
    }

}
