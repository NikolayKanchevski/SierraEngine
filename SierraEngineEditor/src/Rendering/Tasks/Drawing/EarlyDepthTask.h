//
// Created by Nikolay Kanchevski on 12.1.26.
//

#pragma once

#include <SierraEngine/src/Rendering/Graph/RenderTask.h>

namespace SierraEngine
{

    struct EarlyDepthTaskCreateInfo
    {
        const Sierra::Shader& vertexShader;
    };

    class EarlyDepthTask final : public RenderTask
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit EarlyDepthTask(const EarlyDepthTaskCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Setup(RenderGraphLayout& layout, RenderGraphResourceBlackboard& blackboard) override;
        void Build(const Sierra::Device& device, const RenderGraph& graph) override;

    private:
        const Sierra::Shader* vertexShader = nullptr;

        RenderGraphBuffer draws = { };
        RenderGraphPass pass = { };
        std::unique_ptr<Sierra::GraphicsPipeline> pipeline = nullptr;

        void Record(const RenderGraphPassRecordInfo& context) const;

    };

}
