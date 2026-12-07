//
// Created by Nikolay Kanchevski on 12.2.26.
//

#pragma once

#include <SierraEngine/src/Rendering/Graph/GraphicsTask.h>

namespace SierraEngine
{

    struct DeferredRenderTaskCreateInfo
    {
        const Sierra::Shader& geometryVertexShader;
        const Sierra::Shader& geometryFragmentShader;

        const Sierra::Shader& lightingVertexShader;
        const Sierra::Shader& lightingFragmentShader;
    };

    class DeferredRenderTask final : public GraphicsTask
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit DeferredRenderTask(const DeferredRenderTaskCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Setup(RenderGraphLayout& layout, RenderGraphResourceBlackboard& blackboard) override;
        void Build(const Sierra::Device& device, const RenderGraph& graph) override;

        /* --- SETTER METHODS --- */
        void SetAmbientColor(ColorRGB<float32> ambientColor) noexcept;

        /* --- COPY SEMANTICS --- */
        DeferredRenderTask(const DeferredRenderTask&) = delete;
        DeferredRenderTask& operator=(const DeferredRenderTask&) = delete;

        /* --- MOVE SEMANTICS --- */
        DeferredRenderTask(DeferredRenderTask&&) noexcept = default;
        DeferredRenderTask& operator=(DeferredRenderTask&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~DeferredRenderTask() noexcept override = default;

    private:
        const Sierra::Shader* geometryVertexShader = nullptr;
        const Sierra::Shader* geometryFragmentShader = nullptr;
        const Sierra::Shader* lightingVertexShader = nullptr;
        const Sierra::Shader* lightingFragmentShader = nullptr;

        RenderGraphPass geometryPass = { };
        RenderGraphPass lightingPass = { };

        std::unique_ptr<Sierra::GraphicsPipeline> geometryPipeline = nullptr;
        std::unique_ptr<Sierra::GraphicsPipeline> lightingPipeline = nullptr;

        ColorRGB<float32> ambientColor = { 0.03f, 0.04f, 0.05f };

        void RecordGeometry(const RenderGraphPassRecordInfo& recordInfo) const;
        void RecordLighting(const RenderGraphPassRecordInfo& context) const;

    };

}
