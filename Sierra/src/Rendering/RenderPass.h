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
        std::optional<u32> depthAttachment = std::nullopt;

        std::span<const u32> inputs = { };
        std::span<const u32> outputs = { };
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
        [[nodiscard]] virtual u32 GetSubpassCount() const = 0;

        [[nodiscard]] u32 GetAttachmentCount() const { return GetColorAttachmentCount() + HasDepthAttachment(); }
        [[nodiscard]] virtual u32 GetColorAttachmentCount() const = 0;
        [[nodiscard]] virtual bool HasDepthAttachment() const = 0;

    protected:
        /* --- CONSTRUCTORS --- */
        explicit RenderPass(const RenderPassCreateInfo& createInfo);

    };
}