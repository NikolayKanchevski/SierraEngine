//
// Created by Nikolay Kanchevski on 12.3.26.
//

#pragma once

namespace SierraEngine
{

    struct TriangleRenderTaskCreateInfo
    {
        const Sierra::Shader& vertexShader;
        const Sierra::Shader& fragmentShader;
    };

    class TriangleRenderTask final : public GraphicsTask
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit TriangleRenderTask(const TriangleRenderTaskCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Setup(RenderGraphLayout& layout, RenderGraphResourceBlackboard& blackboard) override;
        void Build(const Sierra::Device& device, const RenderGraph& graph) override;

        /* --- COPY SEMANTICS --- */
        TriangleRenderTask(const TriangleRenderTask&) = delete;
        TriangleRenderTask& operator=(const TriangleRenderTask&) = delete;

        /* --- MOVE SEMANTICS --- */
        TriangleRenderTask(TriangleRenderTask&&) noexcept = default;
        TriangleRenderTask& operator=(TriangleRenderTask&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~TriangleRenderTask() noexcept override = default;

    private:
        const Sierra::Shader* vertexShader = nullptr;
        const Sierra::Shader* fragmentShader = nullptr;

        RenderGraphPass pass = { };
        std::unique_ptr<Sierra::GraphicsPipeline> pipeline = nullptr;

        void Record(const RenderGraphPassRecordInfo& recordInfo) const;

    };

}
