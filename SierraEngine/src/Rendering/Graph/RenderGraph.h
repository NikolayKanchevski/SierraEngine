//
// Created by Nikolay Kanchevski on 12.2.26.
//

#pragma once

#include "../Renderer.h"
#include "RenderGraphResources.h"
#include "RenderGraphLayout.h"
#include "RenderGraphTarget.h"

namespace SierraEngine
{

    struct RenderGraphDepth
    {
        RenderGraphImage image = { };
    };

    struct RenderGraphEntityIDs
    {
        RenderGraphImage image = { }; // Entity IDs
    };

    struct RenderGraphNormals
    {
        RenderGraphImage image = { }; // World-space normals within the RGB channels
    };

    struct RenderGraphColor
    {
        RenderGraphImage image = { }; // Linear HDR color, before exposure and tone mapping
    };

    struct RenderGraphDisplayColor
    {
        RenderGraphImage image = { }; // Tone-mapped and sRGB-encoded color, which renderers output
    };

    struct RenderGraphDraws
    {
        RenderGraphBuffer buffer = { };
    };

    struct RenderGraphCreateInfo
    {
        std::string_view name = "Render Graph";
        const Sierra::Device& device;
        const RenderGraphLayout& layout;
    };

    class SIERRA_ENGINE_API RenderGraph final
    {
    public:
        /* --- CONSTANTS --- */
        constexpr static Sierra::ImageFormat PREFERRED_DISPLAY_COLOR_IMAGE_FORMAT = Sierra::ImageFormat::R8G8B8_UNorm;

        /* --- CONSTRUCTORS --- */
        explicit RenderGraph(const RenderGraphCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        [[nodiscard]] RenderGraphTarget CreateTarget(const Sierra::Device& device, Sierra::Dimensions2D dimensions) const;
        void Execute(const CommandFrame& commandFrame, RenderGraphTarget& target, const RenderGraphExecutionBlackboard& blackboard) const;

        /* --- GETTER METHODS --- */
        [[nodiscard]] RenderGraphImage GetOutput() const { return *output; }

        [[nodiscard]] u32 GetSubpass(RenderGraphPass pass) const;
        [[nodiscard]] const Sierra::RenderPass& GetRenderPass(RenderGraphPass pass) const;

    private:
        std::string name = { };

        struct Image
        {
            std::string name = { };
            Sierra::ImageFormat format = Sierra::ImageFormat::Undefined;
            Sierra::ImageUsage usage = Sierra::ImageUsage::Undefined;

            f32 scale = 1.0f;
            Sierra::ClearValue clearValue = { };

            Sierra::ImageCommandUsage exportUsage = Sierra::ImageCommandUsage::None;
        };
        std::vector<Image> images = { };
        std::optional<RenderGraphImage> output = { };

        struct Buffer
        {
            std::string name = { };
            Sierra::BufferUsage usage = Sierra::BufferUsage::Undefined;
            Sierra::BufferMemoryLocation memoryLocation = Sierra::BufferMemoryLocation::Device;

            RenderGraphBufferMemorySizeCallback GetMemorySize = { };
            Sierra::BufferCommandUsage exportUsage = Sierra::BufferCommandUsage::None;
        };
        std::vector<Buffer> buffers = { };

        struct Pass
        {
            std::string name = { };
            std::optional<u32> renderPassIndex = std::nullopt;
            u32 subpassIndex = 0;
            RenderGraphPassRecordCallback RecordCallback = { };
        };
        std::vector<Pass> passes = { };

        struct RenderPass
        {
            std::string name = { };
            std::unique_ptr<Sierra::RenderPass> renderPass = nullptr;
            f32 scale = 1.0f;

            std::vector<u32> attachments = { };
        };
        std::vector<RenderPass> renderPasses = { };

        struct ImageUse
        {
            u32 image = 0;
            Sierra::ImageCommandUsage usage = Sierra::ImageCommandUsage::None;
        };

        struct BufferUse
        {
            u32 buffer = 0;
            Sierra::BufferCommandUsage usage = Sierra::BufferCommandUsage::None;
        };

        struct Step
        {
            std::optional<u32> renderPassIndex = std::nullopt; // Steps without one record a single compute pass
            std::vector<u32> passes = { };

            std::vector<ImageUse> imageUses = { }; // Attachments are also left in these once the render pass ends
            std::vector<BufferUse> bufferUses = { };
        };
        std::vector<Step> steps = { };

        [[nodiscard]] std::vector<u32> GetPassAttachments(const RenderGraphLayout::PassDeclaration& pass) const;
        [[nodiscard]] static std::vector<BufferUse> GetPassBufferUses(const RenderGraphLayout::PassDeclaration& pass);
        [[nodiscard]] std::vector<std::vector<u32>> GroupPasses(const RenderGraphLayout& layout) const;

        void CompileRenderPass(const Sierra::Device& device, const RenderGraphLayout& layout, std::span<const u32> passIndices, std::span<const u32> lastSteps, std::vector<bool>& writtenImages, const std::vector<bool>& writtenBuffers);
        void CompileComputePass(const RenderGraphLayout& layout, u32 passIndex, std::vector<bool>& writtenImages, std::vector<bool>& writtenBuffers);

        void ReserveBuffer(const CommandFrame& commandFrame, RenderGraphTarget& target, u32 buffer, u64 memorySize) const;
        static void SynchronizeImage(Sierra::CommandBuffer& commandBuffer, RenderGraphTarget& target, u32 image, Sierra::ImageCommandUsage usage);
        static void SynchronizeBuffer(Sierra::CommandBuffer& commandBuffer, RenderGraphTarget& target, u32 buffer, Sierra::BufferCommandUsage usage);

    };

}
