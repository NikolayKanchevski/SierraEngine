//
// Created by Nikolay Kanchevski on 12.1.26.
//

#pragma once

#include <SierraEngine/src/Rendering/Graph/GraphicsTask.h>

namespace SierraEngine
{

    struct EarlyDepthTaskCreateInfo
    {
        const Sierra::Shader& vertexShader;
    };

    class EarlyDepthTask final : public GraphicsTask
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit EarlyDepthTask(const EarlyDepthTaskCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Setup(RenderGraphLayout& layout, RenderGraphResourceBlackboard& blackboard) override;
        void Build(const Sierra::Device& device, const RenderGraph& graph) override;

        /* --- COPY SEMANTICS --- */
        EarlyDepthTask(const EarlyDepthTask&) = delete;
        EarlyDepthTask& operator=(const EarlyDepthTask&) = delete;

        /* --- MOVE SEMANTICS --- */
        EarlyDepthTask(EarlyDepthTask&&) noexcept = default;
        EarlyDepthTask& operator=(EarlyDepthTask&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~EarlyDepthTask() noexcept override = default;

    private:
        const Sierra::Shader* vertexShader = nullptr;

        RenderGraphPass pass = { };
        std::unique_ptr<Sierra::GraphicsPipeline> pipeline = nullptr;

        void Record(const RenderGraphPassRecordInfo& context) const;

    };

}
