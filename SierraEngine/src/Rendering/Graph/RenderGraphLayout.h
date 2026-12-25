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

        f32 scale = 1.0f;
        Sierra::ClearValue clearValue = { };
    };

    using RenderGraphBufferMemorySizeCallback = std::function<u64(const RenderGraphExecutionBlackboard&)>;

    struct RenderGraphBufferAddInfo
    {
        std::string_view name = "Buffer";
        const RenderGraphBufferMemorySizeCallback& GetMemorySize;
    };

    struct RenderGraphPassRecordInfo
    {
        Sierra::CommandBuffer& commandBuffer;
        const RenderGraphTarget& target;

        // Whatever the renderer has handed its tasks for this execution of the graph
        const RenderGraphExecutionBlackboard& blackboard;
    };

    using RenderGraphPassRecordCallback = std::function<void(const RenderGraphPassRecordInfo&)>;

    struct RenderGraphPassDepthInfo
    {
        RenderGraphImage image;
        bool writes = false;
    };

    struct RenderGraphPassAddInfo
    {
        std::string_view name = "Pass";

        std::optional<RenderGraphPassDepthInfo> depth = std::nullopt;
        std::span<const RenderGraphImage> samples = { };
        std::span<const RenderGraphImage> inputs = { };
        std::span<const RenderGraphImage> outputs = { };

        std::span<const RenderGraphBuffer> indirectBuffers = { };
        std::span<const RenderGraphBuffer> bufferReads = { };

        const RenderGraphPassRecordCallback& RecordCallback;
    };

    struct RenderGraphComputePassAddInfo
    {
        std::string_view name = "Compute Pass";

        std::span<const RenderGraphBuffer> bufferReads = { };
        std::span<const RenderGraphBuffer> bufferWrites = { };

        std::span<const RenderGraphImage> imageReads = { };
        std::span<const RenderGraphImage> imageWrites = { };

        const RenderGraphPassRecordCallback& RecordCallback;
    };

    class SIERRA_ENGINE_API RenderGraphLayout final
    {
    public:
        /* --- CONSTRUCTORS --- */
        RenderGraphLayout() = default;

        /* --- POLLING METHODS --- */
        RenderGraphImage AddImage(const RenderGraphImageAddInfo& addInfo);
        RenderGraphBuffer AddBuffer(const RenderGraphBufferAddInfo& addInfo);
        RenderGraphPass AddPass(const RenderGraphPassAddInfo& addInfo);
        RenderGraphPass AddComputePass(const RenderGraphComputePassAddInfo& addInfo);
        void SetOutput(RenderGraphImage image);
        void ExportImage(RenderGraphImage image, Sierra::ImageCommandUsage usage);
        void ExportBuffer(RenderGraphBuffer buffer, Sierra::BufferCommandUsage usage);

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::optional<RenderGraphImage> GetOutput() const { return output; }

    private:
        friend class RenderGraph;

        struct ImageDeclaration
        {
            std::string name = { };
            Sierra::ImageFormat format = Sierra::ImageFormat::Undefined;

            f32 scale = 1.0f;
            Sierra::ClearValue clearValue = { };

            Sierra::ImageCommandUsage exportUsage = Sierra::ImageCommandUsage::None; // Usage the image is left in, for whoever reads it once the graph executes
        };
        std::vector<ImageDeclaration> images = { };

        struct BufferDeclaration
        {
            std::string name = { };
            RenderGraphBufferMemorySizeCallback GetMemorySize = { };

            Sierra::BufferCommandUsage exportUsage = Sierra::BufferCommandUsage::None;
        };
        std::vector<BufferDeclaration> buffers = { };

        struct PassDeclaration
        {
            std::string name = { };
            bool compute = false;

            std::optional<u32> depth = std::nullopt;
            bool writesDepth = false;

            std::vector<u32> samples = { };
            std::vector<u32> inputs = { };
            std::vector<u32> outputs = { };

            std::vector<u32> imageReads = { };
            std::vector<u32> imageWrites = { };

            std::vector<u32> indirectBuffers = { };
            std::vector<u32> bufferReads = { };
            std::vector<u32> bufferWrites = { };

            RenderGraphPassRecordCallback RecordCallback = { };
        };
        std::vector<PassDeclaration> passes = { };

        std::optional<RenderGraphImage> output = std::nullopt;

        [[nodiscard]] const std::string* FindImageName(RenderGraphImage image) const;
        [[nodiscard]] const std::string* FindBufferName(RenderGraphBuffer buffer) const;

    };

}
