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
        void Execute(Sierra::CommandBuffer& commandBuffer, RenderGraphTarget& target, const RenderGraphExecutionBlackboard& blackboard) const;

        /* --- GETTER METHODS --- */
        [[nodiscard]] RenderGraphImage GetOutput() const noexcept { return *output; }

        [[nodiscard]] uint32 GetSubpass(RenderGraphPass pass) const;
        [[nodiscard]] const Sierra::RenderPass& GetRenderPass(RenderGraphPass pass) const;

        /* --- COPY SEMANTICS --- */
        RenderGraph(const RenderGraph&) = delete;
        RenderGraph& operator=(const RenderGraph&) = delete;

        /* --- MOVE SEMANTICS --- */
        RenderGraph(RenderGraph&&) noexcept = default;
        RenderGraph& operator=(RenderGraph&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~RenderGraph() noexcept = default;

    private:
        std::string name = { };

        struct Image
        {
            std::string name = { };
            Sierra::ImageFormat format = Sierra::ImageFormat::Undefined;
            Sierra::ImageUsage usage = Sierra::ImageUsage::Undefined;

            float32 scale = 1.0f;
            Sierra::ClearValue clearValue = { };

            Sierra::ImageCommandUsage exportUsage = Sierra::ImageCommandUsage::None;
        };
        std::vector<Image> images = { };
        std::optional<RenderGraphImage> output = { };

        struct Pass
        {
            std::string name = { };
            uint32 renderPassIndex = 0;
            uint32 subpassIndex = 0;
            RenderGraphPassRecordCallback RecordCallback = { };
        };
        std::vector<Pass> passes = { };

        struct ImageUse
        {
            uint32 image = 0;
            Sierra::ImageCommandUsage usage = Sierra::ImageCommandUsage::None;
        };

        struct RenderPass
        {
            std::string name = { };
            std::unique_ptr<Sierra::RenderPass> renderPass = nullptr;
            float32 scale = 1.0f;

            std::vector<uint32> attachments = { };
            std::vector<uint32> passes = { };
            std::vector<ImageUse> imageUses = { }; // Attachments are also left in these once the render pass ends
        };
        std::vector<RenderPass> renderPasses = { };

        [[nodiscard]] std::vector<uint32> GetPassAttachments(const RenderGraphLayout::PassDeclaration& pass) const;
        [[nodiscard]] std::vector<std::vector<uint32>> GroupPasses(const RenderGraphLayout& layout) const;

        void CompileRenderPass(const Sierra::Device& device, const RenderGraphLayout& layout, std::span<const uint32> passIndices, std::span<const uint32> lastRenderPasses, std::vector<bool>& writtenImages);
        static void SynchronizeImage(Sierra::CommandBuffer& commandBuffer, RenderGraphTarget& target, uint32 image, Sierra::ImageCommandUsage usage);

    };

}
