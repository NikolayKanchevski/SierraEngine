//
// Created by Nikolay Kanchevski on 12.2.26.
//

#pragma once

#include <SierraEngine/src/Rendering/Graph/GraphicsTask.h>

namespace SierraEngine
{

    struct ToneMapTaskCreateInfo
    {
        const Sierra::Shader& vertexShader;
        const Sierra::Shader& fragmentShader;
    };

    class ToneMapTask final : public GraphicsTask
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit ToneMapTask(const ToneMapTaskCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Setup(RenderGraphLayout& layout, RenderGraphResourceBlackboard& blackboard) override;
        void Build(const Sierra::Device& device, const RenderGraph& graph) override;

        /* --- SETTER METHODS --- */
        void SetExposure(float32 exposure) noexcept;

        /* --- COPY SEMANTICS --- */
        ToneMapTask(const ToneMapTask&) = delete;
        ToneMapTask& operator=(const ToneMapTask&) = delete;

        /* --- MOVE SEMANTICS --- */
        ToneMapTask(ToneMapTask&&) noexcept = default;
        ToneMapTask& operator=(ToneMapTask&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~ToneMapTask() noexcept override = default;

    private:
        const Sierra::Shader* vertexShader = nullptr;
        const Sierra::Shader* fragmentShader = nullptr;

        RenderGraphPass pass = { };
        std::unique_ptr<Sierra::GraphicsPipeline> pipeline = nullptr;

        float32 exposure = 1.0f;

        void Record(const RenderGraphPassRecordInfo& recordInfo) const;

    };

}
