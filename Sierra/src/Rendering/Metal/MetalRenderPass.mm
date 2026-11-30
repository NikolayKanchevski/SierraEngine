//
// Created by Nikolay Kanchevski on 10.12.23.
//

#include "MetalRenderPass.h"

#include "MetalImage.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    MTLLoadAction AttachmentLoadOperationToLoadAction(const RenderPassAttachmentLoadOperation loadOperation) noexcept
    {
        switch (loadOperation)
        {
            case RenderPassAttachmentLoadOperation::Clear:        return MTLLoadActionClear;
            case RenderPassAttachmentLoadOperation::Load:         return MTLLoadActionLoad;
        }

        return MTLLoadActionDontCare;
    }

    MTLStoreAction AttachmentStoreOperationToStoreAction(const RenderPassAttachmentStoreOperation storeOperation) noexcept
    {
        switch (storeOperation)
        {
            case RenderPassAttachmentStoreOperation::Store:       return MTLStoreActionStore;
            case RenderPassAttachmentStoreOperation::Discard:     return MTLStoreActionDontCare;
        }

        return MTLStoreActionDontCare;
    }

    /* --- CONSTRUCTORS --- */

    MetalRenderPass::MetalRenderPass(const MetalDevice& device, const RenderPassCreateInfo& createInfo)
        : MetalResource(createInfo.name), RenderPass(createInfo)
    {
        attachmentReferences.resize(createInfo.attachments.size());
        subpasses.resize(createInfo.subpassDescriptions.size());

        for (size i = 0; i < subpasses.size(); i++)
        {
            const SubpassDescription& subpassDescription = createInfo.subpassDescriptions[i];
            MetalSubpass& subpass = subpasses[i];
            subpass.inputs.assign(subpassDescription.inputs.begin(), subpassDescription.inputs.end());

            // Configure a dedicated render pass for every subpass, because Metal lacks support for them
            MTLRenderPassDescriptor* const subpassDescriptor = subpass.renderPass = [[MTLRenderPassDescriptor alloc] init];
            for (const uint32 renderTargetIndex : subpassDescription.renderTargets)
            {
                const RenderPassAttachment& renderTarget = createInfo.attachments[renderTargetIndex];

                MTLRenderPassAttachmentDescriptor* attachmentDescriptor = nullptr;

                const bool depthAttachment = IsImageFormatDepth(renderTarget.format);
                if (!depthAttachment)
                {
                    // NOTE: Color attachments are indexed by their order within the subpass (which is what fragment outputs and pipeline color formats use), and not by their index within the render pass
                    attachmentDescriptor = [[subpassDescriptor colorAttachments] objectAtIndexedSubscript: subpass.colorFormats.size()];
                    subpass.colorFormats.emplace_back(renderTarget.format);
                    colorAttachmentCount++;
                }
                else
                {
                    attachmentDescriptor = [subpassDescriptor depthAttachment];
                    subpass.depthFormat = renderTarget.format;

                    hasDepthAttachment = true;
                    writesToDepthAttachment = true;
                }

                // Configure attachment
                attachmentReferences[renderTargetIndex].emplace_back(attachmentDescriptor);
                if (renderTarget.sampling == ImageSampling::x1)
                {
                    [attachmentDescriptor setLoadAction: AttachmentLoadOperationToLoadAction(renderTarget.loadOperation)];
                    [attachmentDescriptor setStoreAction: AttachmentStoreOperationToStoreAction(renderTarget.storeOperation)];
                }
                else
                {
                    [attachmentDescriptor setLoadAction: AttachmentLoadOperationToLoadAction(renderTarget.loadOperation)];
                    [attachmentDescriptor setStoreAction: MTLStoreActionMultisampleResolve];
                }
            }
        }

        if (!writesToDepthAttachment)
        {
            const auto iterator = std::ranges::find_if(createInfo.attachments, [](const RenderPassAttachment& attachment) -> bool { return IsImageFormatDepth(attachment.format); });
            hasDepthAttachment = iterator != createInfo.attachments.end();
        }
    }

    /* --- GETTER METHODS --- */

    MTLRenderPassDescriptor* MetalRenderPass::GetSubpassRenderPass(const size subpassIndex) const
    {
        SR_THROW_IF(subpassIndex >= subpasses.size(), ValueOutOfRangeError(SR_FORMAT("Cannot get invalid subpass [{0}] of Metal render pass [{1}]", subpassIndex, GetName()), subpassIndex, size(0), subpasses.size() - 1));
        return subpasses[subpassIndex].renderPass;
    }

    size MetalRenderPass::GetSubpassColorAttachmentCount(const size subpassIndex) const
    {
        SR_THROW_IF(subpassIndex >= subpasses.size(), ValueOutOfRangeError(SR_FORMAT("Cannot get color attachment count of invalid subpass [{0}] of Metal render pass [{1}]", subpassIndex, GetName()), subpassIndex, size(0), subpasses.size() - 1));
        return subpasses[subpassIndex].colorFormats.size();
    }

    std::span<const uint32> MetalRenderPass::GetSubpassInputs(const size subpassIndex) const
    {
        SR_THROW_IF(subpassIndex >= subpasses.size(), ValueOutOfRangeError(SR_FORMAT("Cannot get inputs of invalid subpass [{0}] of Metal render pass [{1}]", subpassIndex, GetName()), subpassIndex, size(0), subpasses.size() - 1));
        return subpasses[subpassIndex].inputs;
    }

    ImageFormat MetalRenderPass::GetSubpassColorAttachmentFormat(const size subpassIndex, const size attachmentIndex) const
    {
        SR_THROW_IF(subpassIndex >= subpasses.size(), ValueOutOfRangeError(SR_FORMAT("Cannot get depth attachment format of invalid subpass [{0}] of Metal render pass [{1}]", subpassIndex, GetName()), subpassIndex, size(0), subpasses.size() - 1));

        const MetalSubpass& subpass = subpasses[subpassIndex];
        SR_THROW_IF(attachmentIndex >= subpass.colorFormats.size(), ValueOutOfRangeError(SR_FORMAT("Cannot get format of invalid color attachment [{0}] of Metal render pass [{1}]", attachmentIndex, GetName()), attachmentIndex, size(0), subpass.colorFormats.size() - 1));

        return subpass.colorFormats[attachmentIndex];
    }

    ImageFormat MetalRenderPass::GetSubpassDepthAttachmentFormat(const size subpassIndex) const
    {
        SR_THROW_IF(subpassIndex >= subpasses.size(), ValueOutOfRangeError(SR_FORMAT("Cannot get depth attachment's format of invalid subpass [{0}] of Metal render pass [{1}]", subpassIndex, GetName()), subpassIndex, size(0), subpasses.size() - 1));
        return subpasses[subpassIndex].depthFormat;
    }

    std::span<MTLRenderPassAttachmentDescriptor* const> MetalRenderPass::GetAttachmentReferences(const size attachmentIndex) const
    {
        SR_THROW_IF(attachmentIndex >= attachmentReferences.size(), ValueOutOfRangeError(SR_FORMAT("Cannot get invalid attachment [{0}]'s references of Metal render pass [{1}]", attachmentIndex, GetName()), attachmentIndex, size(0), attachmentReferences.size() - 1));
        return attachmentReferences[attachmentIndex];
    }

    /* --- DESTRUCTOR --- */

    MetalRenderPass::~MetalRenderPass() noexcept
    {
        for (const MetalSubpass& subpass : subpasses)
        {
            [subpass.renderPass release];
        }
    }

}
