//
// Created by Nikolay Kanchevski on 25.12.26.
//

#pragma once

#include <SierraEngine/src/Rendering/Graph/RenderTask.h>

namespace SierraEngine
{

    struct FrustumCullTaskCreateInfo
    {
        const Sierra::Shader& computeShader;
    };

    class FrustumCullTask final : public RenderTask
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit FrustumCullTask(const FrustumCullTaskCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Setup(RenderGraphLayout& layout, RenderGraphResourceBlackboard& blackboard) override;
        void Build(const Sierra::Device& device, const RenderGraph& graph) override;

    private:
        const Sierra::Shader* computeShader = nullptr;

        RenderGraphBuffer draws = { };
        std::unique_ptr<Sierra::ComputePipeline> pipeline = nullptr;

        void Record(const RenderGraphPassRecordInfo& context) const;

    };

}
