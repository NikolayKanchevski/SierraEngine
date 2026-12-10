//
// Created by Nikolay Kanchevski on 12.2.26.
//

#include "DeferredRenderTask.h"

#include <SierraEngine/src/Rendering/Objects/DrawScene.h>

namespace SierraEngine
{

    namespace
    {
        constexpr Sierra::ImageFormat PREFERRED_ALBEDO_IMAGE_FORMAT = Sierra::ImageFormat::R8G8B8A8_SRGB;
        constexpr Sierra::ImageFormat PREFERRED_NORMAL_SHININESS_IMAGE_FORMAT = Sierra::ImageFormat::R16G16B16A16_Float;
        constexpr Sierra::ImageFormat PREFERRED_SCENE_COLOR_IMAGE_FORMAT = Sierra::ImageFormat::R16G16B16A16_Float;
        constexpr Sierra::ImageFormat PREFERRED_ENTITY_IDS_IMAGE_FORMAT = Sierra::ImageFormat::R32_UInt;
        constexpr Sierra::ClearValue ENTITY_IDS_IMAGE_CLEAR_VALUE = Sierra::ColorToClearValue(std::numeric_limits<u32>::max());

        struct alignas(16) GeometryPushConstant
        {
            u32 sceneStorageBufferID = 0;
            u32 viewIndex = 0;
            u32 meshIndex = 0;
        };

        struct alignas(16) LightingPushConstant
        {
            u32 sceneStorageBufferID = 0;
            u32 viewIndex = 0;

            alignas(16) f32x3 ambientColor = { 0.0f, 0.0f, 0.0f };
        };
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

        const RenderGraphImage depth = foundDepth->image;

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
            .RecordCallback = [this](const RenderGraphPassRecordInfo& context) -> void { RecordGeometry(context); }
        });

        lightingPass = layout.AddPass({
            .name = "Deferred Lighting",
            .inputs = {{ depth, albedo, normalShininess }},
            .outputs = {{ sceneColor }},
            .RecordCallback = [this](const RenderGraphPassRecordInfo& context) -> void { RecordLighting(context); }
        });

        // Keep entity IDs past the graph, so entities under the cursor can be copied out of them and picked
        layout.ExportImage(entityIDs, Sierra::ImageCommandUsage::MemoryRead);

        blackboard.Add<RenderGraphEntityIDs>({ .image = entityIDs });
        blackboard.Add<RenderGraphNormals>({ .image = normalShininess });
        blackboard.Add<RenderGraphColor>({ .image = sceneColor });
    }

    void DeferredRenderTask::Build(const Sierra::Device& device, const RenderGraph& graph)
    {
        APP_THROW_IF(device.CreateGraphicsPipeline({
            .name = "Deferred Geometry Pipeline",
            .vertexInputs = {{ Sierra::VertexInput::Position_3D, Sierra::VertexInput::Normal_3D, Sierra::VertexInput::UV }},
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

        const DrawSceneView* const foundDrawSceneView = recordInfo.blackboard.Find<DrawSceneView>();
        APP_THROW_IF(foundDrawSceneView == nullptr, Sierra::InvalidOperationError("Cannot record geometry pass of deferred render task, as no [DrawSceneView] has been set"));

        const DrawSceneView& view = *foundDrawSceneView;
        const DrawScene& drawScene = view.drawScene;
        const std::span<const MeshView> meshes = drawScene.GetMeshes();
        for (u32 i = 0; i < meshes.size(); i++)
        {
            const MeshView& mesh = meshes[i];
            if (mesh.indexCount == 0) continue;

            const GeometryPushConstant pushConstant
            {
                .sceneStorageBufferID = drawScene.GetStorageBufferID().GetValue(),
                .viewIndex = view.viewIndex,
                .meshIndex = i
            };
            commandBuffer.PushConstantsAs(pushConstant);
            commandBuffer.DrawIndexed(mesh.indexCount, mesh.indexOffset, mesh.vertexOffset);
        }
    }

    void DeferredRenderTask::RecordLighting(const RenderGraphPassRecordInfo& context) const
    {
        Sierra::CommandBuffer& commandBuffer = context.commandBuffer;
        commandBuffer.BindPipeline(*lightingPipeline);

        const DrawSceneView* const foundDrawSceneView = context.blackboard.Find<DrawSceneView>();
        APP_THROW_IF(foundDrawSceneView == nullptr, Sierra::InvalidOperationError("Cannot record lighting pass of deferred render task, as no [DrawSceneView] has been set"));

        const DrawSceneView& view = *foundDrawSceneView;
        const LightingPushConstant pushConstant
        {
            .sceneStorageBufferID = view.drawScene.GetStorageBufferID().GetValue(),
            .viewIndex = view.viewIndex,
            .ambientColor = ambientColor
        };
        commandBuffer.PushConstantsAs(pushConstant);
        commandBuffer.Draw(FULLSCREEN_TRIANGLE_VERTEX_COUNT, 0);
    }

}
