//pu
// Created by Nikolay Kanchevski on 12.2.26.
//

#include "DeferredRenderTask.h"

namespace SierraEngine
{

    namespace
    {
        constexpr Sierra::ImageFormat PREFERRED_ALBEDO_IMAGE_FORMAT = Sierra::ImageFormat::R8G8B8_SRGB;
        constexpr Sierra::ImageFormat PREFERRED_NORMAL_SHININESS_IMAGE_FORMAT = Sierra::ImageFormat::R16G16B16A16_Float;
        constexpr Sierra::ImageFormat PREFERRED_SCENE_COLOR_IMAGE_FORMAT = Sierra::ImageFormat::R16G16B16A16_Float;

        constexpr uint32 FULLSCREEN_TRIANGLE_VERTEX_COUNT = 3;

        struct alignas(16) GeometryPushConstant
        {
            uint32 sceneUniformBufferID = 0;
            uint32 viewIndex = 0;
            uint32 meshIndex = 0;
        };

        struct alignas(16) LightingPushConstant
        {
            uint32 sceneUniformBufferID = 0;
            uint32 viewIndex = 0;

            alignas(16) Vector3 ambientColor = { 0.0f, 0.0f, 0.0f };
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
        const RenderGraphImage depth = blackboard.Get<RenderGraphDepth>().depth;

        const RenderGraphImage albedo = layout.AddImage({ .name = "Albedo", .format = PREFERRED_ALBEDO_IMAGE_FORMAT });
        const RenderGraphImage normalShininess = layout.AddImage({ .name = "Normal + Shininess", .format = PREFERRED_NORMAL_SHININESS_IMAGE_FORMAT });
        const RenderGraphImage sceneColor = layout.AddImage({ .name = "Scene Color", .format = PREFERRED_SCENE_COLOR_IMAGE_FORMAT });

        geometryPass = layout.AddPass({
            .name = "Deferred Geometry",
            .depth = depth,
            .outputs = {{ albedo, normalShininess }},
            .RecordCallback = [this](const RenderGraphPassRecordInfo& context) -> void { RecordGeometry(context); }
        });

        lightingPass = layout.AddPass({
            .name = "Deferred Lighting",
            .inputs = {{ depth, albedo, normalShininess }},
            .outputs = {{ sceneColor }},
            .RecordCallback = [this](const RenderGraphPassRecordInfo& context) -> void { RecordLighting(context); }
        });

        // Normals keep shininess within their alpha channel, which other tasks ignore
        blackboard.Add<RenderGraphNormals>({ .normals = normalShininess });
        blackboard.Add<RenderGraphColor>({ .color = sceneColor });
    }

    void DeferredRenderTask::Build(const Sierra::Device& device, const RenderGraph& graph)
    {
        geometryPipeline = device.CreateGraphicsPipeline({
            .name = "Deferred Geometry Pipeline",
            .vertexInputs = {{ Sierra::VertexInput::Position_3D, Sierra::VertexInput::Normal_3D, Sierra::VertexInput::UV }},
            .vertexShader = *geometryVertexShader,
            .fragmentShader = geometryFragmentShader,
            .pushConstantMemorySize = sizeof(GeometryPushConstant),
            .templateRenderPass = graph.GetRenderPass(geometryPass),
            .subpassIndex = graph.GetSubpass(geometryPass),
            .cullMode = Sierra::CullMode::Back
        });

        lightingPipeline = device.CreateGraphicsPipeline({
            .name = "Deferred Lighting Pipeline",
            .vertexShader = *lightingVertexShader,
            .fragmentShader = lightingFragmentShader,
            .pushConstantMemorySize = sizeof(LightingPushConstant),
            .templateRenderPass = graph.GetRenderPass(lightingPass),
            .subpassIndex = graph.GetSubpass(lightingPass)
        });
    }

    /* --- SETTER METHODS --- */

    void DeferredRenderTask::SetAmbientColor(const ColorRGB givenAmbientColor) noexcept
    {
        ambientColor = givenAmbientColor;
    }

    /* --- PRIVATE METHODS --- */

    void DeferredRenderTask::RecordGeometry(const RenderGraphPassRecordInfo& context) const
    {
        Sierra::CommandBuffer& commandBuffer = context.commandBuffer;
        commandBuffer.BindPipeline(*geometryPipeline);

        const RenderSceneView& view = context.blackboard.Get<RenderSceneView>();
        const RenderScene& renderScene = view.renderScene;
        const std::span<const MeshView> meshes = renderScene.GetMeshes();
        for (uint32 i = 0; i < meshes.size(); i++)
        {
            const MeshView& mesh = meshes[i];
            if (mesh.indexCount == 0) continue;

            const GeometryPushConstant pushConstant
            {
                .sceneUniformBufferID = renderScene.GetUniformBufferID().GetValue(),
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

        const RenderSceneView& view = context.blackboard.Get<RenderSceneView>();
        const LightingPushConstant pushConstant
        {
            .sceneUniformBufferID = view.renderScene.GetUniformBufferID().GetValue(),
            .viewIndex = view.viewIndex,
            .ambientColor = ambientColor
        };
        commandBuffer.PushConstantsAs(pushConstant);
        commandBuffer.Draw(FULLSCREEN_TRIANGLE_VERTEX_COUNT, 0);
    }

}
