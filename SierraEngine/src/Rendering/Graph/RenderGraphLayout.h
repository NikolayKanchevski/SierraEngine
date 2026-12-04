//
// Created by Nikolay Kanchevski on 12.2.26.
//

#pragma once

#include "RenderGraphTarget.h"
#include "RenderGraphExecutionBlackboard.h"
#include "../Renderer.h"

namespace SierraEngine
{

    struct RenderGraphImageAddInfo
    {
        std::string_view name = "Image";
        Sierra::ImageFormat format = Sierra::ImageFormat::Undefined;

        float32 scale = 1.0f;
        Color32 clearColor = { 0.0f, 0.0f, 0.0f, 1.0f };
    };

    struct RenderGraphPassRecordInfo
    {
        Sierra::CommandBuffer& commandBuffer;
        const RenderGraphTarget& target;

        // Whatever the renderer has handed its tasks for this execution of the graph
        const RenderGraphExecutionBlackboard& blackboard;
    };

    using RenderGraphPassRecordCallback = std::function<void(const RenderGraphPassRecordInfo&)>;

    struct RenderGraphPassAddInfo
    {
        std::string_view name = "Pass";

        RenderGraphImage depth = { };
        bool writesDepth = false;

        std::span<const RenderGraphImage> samples = { };
        std::span<const RenderGraphImage> inputs = { };
        std::span<const RenderGraphImage> outputs = { };

        const RenderGraphPassRecordCallback& RecordCallback;
    };

    class SIERRA_ENGINE_API RenderGraphLayout final
    {
    public:
        /* --- CONSTRUCTORS --- */
        RenderGraphLayout() = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] RenderGraphImage AddImage(const RenderGraphImageAddInfo& addInfo);
        [[nodiscard]] RenderGraphPass AddPass(const RenderGraphPassAddInfo& addInfo);
        void SetOutput(RenderGraphImage image);

        /* --- GETTER METHODS --- */
        [[nodiscard]] RenderGraphImage GetOutput() const noexcept { return output; }

        /* --- COPY SEMANTICS --- */
        RenderGraphLayout(const RenderGraphLayout&) = delete;
        RenderGraphLayout& operator=(const RenderGraphLayout&) = delete;

        /* --- MOVE SEMANTICS --- */
        RenderGraphLayout(RenderGraphLayout&&) noexcept = default;
        RenderGraphLayout& operator=(RenderGraphLayout&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~RenderGraphLayout() noexcept = default;

    private:
        friend class RenderGraph;

        struct ImageDeclaration
        {
            std::string name = { };
            Sierra::ImageFormat format = Sierra::ImageFormat::Undefined;

            float32 scale = 1.0f;
            Color32 clearColor = { };
        };
        std::vector<ImageDeclaration> images = { };

        struct PassDeclaration
        {
            std::string name = { };

            std::optional<uint32> depth = std::nullopt;
            bool writesDepth = false;

            std::vector<uint32> samples = { };
            std::vector<uint32> inputs = { };
            std::vector<uint32> outputs = { };

            RenderGraphPassRecordCallback RecordCallback = { };
        };
        std::vector<PassDeclaration> passes = { };

        RenderGraphImage output = { };

        [[nodiscard]] const std::string& GetImageName(RenderGraphImage image, std::string_view usage) const;

    };

}
