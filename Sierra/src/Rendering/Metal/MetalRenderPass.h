//
// Created by Nikolay Kanchevski on 10.12.23.
//

#pragma once

#if !defined(__OBJC__)
    namespace Sierra
    {
        using MTLRenderPassDescriptor = void;
        using MTLRenderPassAttachmentDescriptor = void;
    }
#endif

#include "../RenderPass.h"
#include "MetalResource.h"

#include "MetalDevice.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API MTLLoadAction AttachmentLoadOperationToLoadAction(RenderPassAttachmentLoadOperation loadOperation);
    [[nodiscard]] SIERRA_API MTLStoreAction AttachmentStoreOperationToStoreAction(RenderPassAttachmentStoreOperation storeOperation);

    class SIERRA_API MetalRenderPass final : public RenderPass, public MetalResource
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] u32 GetSubpassCount() const override { return static_cast<u32>(subpasses.size()); }

        [[nodiscard]] u32 GetColorAttachmentCount() const override { return colorAttachmentCount; }
        [[nodiscard]] bool HasDepthAttachment() const override { return hasDepthAttachment; }

        [[nodiscard]] MTLRenderPassDescriptor* GetSubpassRenderPass(size subpassIndex) const;
        [[nodiscard]] size GetSubpassColorAttachmentCount(size subpassIndex) const;
        [[nodiscard]] std::span<const u32> GetSubpassInputs(size subpassIndex) const;

        [[nodiscard]] ImageFormat GetSubpassColorAttachmentFormat(size subpassIndex, size attachmentIndex) const;
        [[nodiscard]] ImageFormat GetSubpassDepthAttachmentFormat(size subpassIndex) const;
        [[nodiscard]] bool SubpassWritesDepthAttachment(size subpassIndex) const;

        [[nodiscard]] std::span<MTLRenderPassAttachmentDescriptor* const> GetAttachmentReferences(size attachmentIndex) const;
        [[nodiscard]] bool WritesToDepthAttachment() const { return writesToDepthAttachment; }

        /* --- DESTRUCTOR --- */
        ~MetalRenderPass() override;

    private:
        friend class MetalDevice;

        /* --- CONSTRUCTORS --- */
        MetalRenderPass() = default;

        /* --- PROPERTIES --- */

        struct MetalSubpass
        {
            std::vector<ImageFormat> colorFormats = { };
            ImageFormat depthFormat = ImageFormat::Undefined;
            bool writesDepthAttachment = false;
            std::vector<u32> inputs = { }; // Indices of attachments, in the order shaders read them in
            MTLRenderPassDescriptor* renderPass = nil;
        };

        std::vector<MetalSubpass> subpasses = { };
        std::vector<std::vector<MTLRenderPassAttachmentDescriptor*>> attachmentReferences = { };

        u32 colorAttachmentCount = 0;
        bool hasDepthAttachment = false;
        bool writesToDepthAttachment = false;

    };

}
