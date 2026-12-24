//
// Created by Nikolay Kanchevski on 12.3.26.
//

#pragma once

#include <SierraEngine/src/Rendering/Graph/GraphicsTask.h>

#include "Shaders/FXAA.slang"

namespace SierraEngine
{

    struct FXAATaskCreateInfo
    {
        const Sierra::Shader& vertexShader;
        const Sierra::Shader& fragmentShader;
        FXAAQuality quality = FXAAQuality::High;
    };

    class FXAATask final : public GraphicsTask
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit FXAATask(const FXAATaskCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Setup(RenderGraphLayout& layout, RenderGraphResourceBlackboard& blackboard) override;
        void Build(const Sierra::Device& device, const RenderGraph& graph) override;

        /* --- SETTER METHODS --- */
        void SetQuality(FXAAQuality quality);

    private:
        const Sierra::Shader* vertexShader = nullptr;
        const Sierra::Shader* fragmentShader = nullptr;
        FXAAQuality quality = FXAAQuality::Standard;

        RenderGraphImage input = { };
        RenderGraphPass pass = { };

        std::unique_ptr<Sierra::Sampler> sampler = nullptr;
        std::unique_ptr<Sierra::GraphicsPipeline> pipeline = nullptr;
        void Record(const RenderGraphPassRecordInfo& recordInfo) const;

    };
}