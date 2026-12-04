//
// Created by Nikolay Kanchevski on 10.12.23.
//

#pragma once

#include "RenderingResource.h"

#include "Image.h"

namespace Sierra
{

    enum class RenderPassAttachmentLoadOperation : bool
    {
        Clear,
        Load
    };

    enum class RenderPassAttachmentStoreOperation : bool
    {
        Store,
        Discard
    };

    struct RenderPassAttachment
    {
        ImageFormat format = ImageFormat::Undefined;
        ImageSampling sampling = ImageSampling::x1;

        RenderPassAttachmentLoadOperation loadOperation = RenderPassAttachmentLoadOperation::Clear;
        RenderPassAttachmentStoreOperation storeOperation = RenderPassAttachmentStoreOperation::Store;
    };

    struct SubpassDescription
    {
        std::optional<uint32> depthAttachment = std::nullopt;

        std::span<const uint32> inputs = { };
        std::span<const uint32> outputs = { };
    };

    struct RenderPassCreateInfo
    {
        std::string_view name = "Render Pass";
        std::span<const RenderPassAttachment> attachments = { };
        std::span<const SubpassDescription> subpassDescriptions = { };
    };

    class SIERRA_API RenderPass : public virtual RenderingResource
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual uint32 GetSubpassCount() const noexcept = 0;

        [[nodiscard]] uint32 GetAttachmentCount() const noexcept { return GetColorAttachmentCount() + HasDepthAttachment(); }
        [[nodiscard]] virtual uint32 GetColorAttachmentCount() const noexcept = 0;
        [[nodiscard]] virtual bool HasDepthAttachment() const noexcept = 0;

        /* --- COPY SEMANTICS --- */
        RenderPass(const RenderPass&) = delete;
        RenderPass& operator=(const RenderPass&) = delete;

        /* --- DESTRUCTOR --- */
        ~RenderPass() noexcept override = default;

    protected:
        /* --- CONSTRUCTORS --- */
        explicit RenderPass(const RenderPassCreateInfo& createInfo);

        /* --- MOVE SEMANTICS --- */
        RenderPass(RenderPass&&) noexcept = default;
        RenderPass& operator=(RenderPass&&) noexcept = default;

    };
}