//
// Created by Nikolay Kanchevski on 10.12.23.
//

#include "MetalRenderPass.h"

#include "MetalImage.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    MTLLoadAction AttachmentLoadOperationToLoadAction(const RenderPassAttachmentLoadOperation loadOperation)
    {
        switch (loadOperation)
        {
            case RenderPassAttachmentLoadOperation::Clear:        return MTLLoadActionClear;
            case RenderPassAttachmentLoadOperation::Load:         return MTLLoadActionLoad;
        }

        std::unreachable();
    }

    MTLStoreAction AttachmentStoreOperationToStoreAction(const RenderPassAttachmentStoreOperation storeOperation)
    {
        switch (storeOperation)
        {
            case RenderPassAttachmentStoreOperation::Store:       return MTLStoreActionStore;
            case RenderPassAttachmentStoreOperation::Discard:     return MTLStoreActionDontCare;
        }

        std::unreachable();
    }

    /* --- CONSTRUCTORS --- */

    DeviceResult MetalDevice::CreateRenderPass(const RenderPassCreateInfo& createInfo, std::unique_ptr<RenderPass>& outRenderPass) const
    {
        if (const DeviceResult result = Device::CreateRenderPass(createInfo, outRenderPass); result != DeviceResult::Success)
            return result;

        std::unique_ptr<MetalRenderPass> metalRenderPass(new MetalRenderPass());
        metalRenderPass->name = createInfo.name;

        metalRenderPass->attachmentReferences.resize(createInfo.attachments.size());
        metalRenderPass->subpasses.resize(createInfo.subpassDescriptions.size());

        // Find the first and last subpass to use every attachment
        std::vector<size> firstUses(createInfo.attachments.size(), std::numeric_limits<size>::max());
        std::vector<size> lastUses(createInfo.attachments.size(), 0);
        for (size i = 0; i < createInfo.subpassDescriptions.size(); i++)
        {
            const SubpassDescription& subpassDescription = createInfo.subpassDescriptions[i];
            const auto UseAttachment = [&firstUses, &lastUses, i](const u32 attachmentIndex) -> void
            {
                firstUses[attachmentIndex] = std::min(firstUses[attachmentIndex], i);
                lastUses[attachmentIndex] = std::max(lastUses[attachmentIndex], i);
            };

            for (const u32 output : subpassDescription.outputs) UseAttachment(output);
            for (const u32 input : subpassDescription.inputs) UseAttachment(input);
            if (subpassDescription.depthAttachment.has_value()) UseAttachment(*subpassDescription.depthAttachment);
        }

        // Only apply load and store operations of attachments within their first and last subpass, as every subpass is encoded on its own, and must otherwise keep their contents
        const auto GetLoadAction = [&createInfo, &firstUses](const u32 attachmentIndex, const size subpassIndex) -> MTLLoadAction
        {
            return subpassIndex == firstUses[attachmentIndex] ? AttachmentLoadOperationToLoadAction(createInfo.attachments[attachmentIndex].loadOperation) : MTLLoadActionLoad;
        };
        const auto GetStoreAction = [&createInfo, &lastUses](const u32 attachmentIndex, const size subpassIndex) -> MTLStoreAction
        {
            return subpassIndex == lastUses[attachmentIndex] ? AttachmentStoreOperationToStoreAction(createInfo.attachments[attachmentIndex].storeOperation) : MTLStoreActionStore;
        };

        for (size i = 0; i < metalRenderPass->subpasses.size(); i++)
        {
            const SubpassDescription& subpassDescription = createInfo.subpassDescriptions[i];
            MetalRenderPass::MetalSubpass& subpass = metalRenderPass->subpasses[i];
            subpass.inputs.assign(subpassDescription.inputs.begin(), subpassDescription.inputs.end());

            // Configure a dedicated render pass for every subpass, because Metal lacks support for them
            MTLRenderPassDescriptor* const subpassDescriptor = subpass.renderPass = [[MTLRenderPassDescriptor alloc] init];
            for (const u32 outputIndex : subpassDescription.outputs)
            {
                const RenderPassAttachment& output = createInfo.attachments[outputIndex];

                MTLRenderPassAttachmentDescriptor* attachmentDescriptor = nullptr;

                const bool depthAttachment = IsImageFormatDepth(output.format);
                if (!depthAttachment)
                {
                    // NOTE: Color attachments are indexed by their order within the subpass (which is what fragment outputs and pipeline color formats use), and not by their index within the render pass
                    attachmentDescriptor = [[subpassDescriptor colorAttachments] objectAtIndexedSubscript: subpass.colorFormats.size()];
                    subpass.colorFormats.emplace_back(output.format);
                    metalRenderPass->colorAttachmentCount++;
                }
                else
                {
                    attachmentDescriptor = [subpassDescriptor depthAttachment];
                    subpass.depthFormat = output.format;
                    subpass.writesDepthAttachment = true;

                    metalRenderPass->hasDepthAttachment = true;
                    metalRenderPass->writesToDepthAttachment = true;
                }

                // Configure attachment
                metalRenderPass->attachmentReferences[outputIndex].emplace_back(attachmentDescriptor);
                if (output.sampling == ImageSampling::x1)
                {
                    [attachmentDescriptor setLoadAction: GetLoadAction(outputIndex, i)];
                    [attachmentDescriptor setStoreAction: GetStoreAction(outputIndex, i)];
                }
                else
                {
                    [attachmentDescriptor setLoadAction: GetLoadAction(outputIndex, i)];
                    [attachmentDescriptor setStoreAction: i == lastUses[outputIndex] ? MTLStoreActionMultisampleResolve : MTLStoreActionStoreAndMultisampleResolve];
                }
            }

            if (subpassDescription.depthAttachment.has_value() && !subpass.writesDepthAttachment)
            {
                const RenderPassAttachment& depthAttachment = createInfo.attachments[*subpassDescription.depthAttachment];

                MTLRenderPassDepthAttachmentDescriptor* const attachmentDescriptor = [subpassDescriptor depthAttachment];
                subpass.depthFormat = depthAttachment.format;
                metalRenderPass->hasDepthAttachment = true;

                metalRenderPass->attachmentReferences[*subpassDescription.depthAttachment].emplace_back(attachmentDescriptor);
                [attachmentDescriptor setLoadAction: GetLoadAction(*subpassDescription.depthAttachment, i)];
                [attachmentDescriptor setStoreAction: GetStoreAction(*subpassDescription.depthAttachment, i)];
            }
        }

        if (!metalRenderPass->writesToDepthAttachment)
        {
            const auto iterator = std::ranges::find_if(createInfo.attachments, [](const RenderPassAttachment& attachment) -> bool { return IsImageFormatDepth(attachment.format); });
            metalRenderPass->hasDepthAttachment = iterator != createInfo.attachments.end();
        }

        outRenderPass = std::move(metalRenderPass);
        return DeviceResult::Success;
    }

    /* --- GETTER METHODS --- */

    MTLRenderPassDescriptor* MetalRenderPass::GetSubpassRenderPass(const size subpassIndex) const
    {
        return subpasses[subpassIndex].renderPass;
    }

    size MetalRenderPass::GetSubpassColorAttachmentCount(const size subpassIndex) const
    {
        return subpasses[subpassIndex].colorFormats.size();
    }

    std::span<const u32> MetalRenderPass::GetSubpassInputs(const size subpassIndex) const
    {
        return subpasses[subpassIndex].inputs;
    }

    ImageFormat MetalRenderPass::GetSubpassColorAttachmentFormat(const size subpassIndex, const size attachmentIndex) const
    {
        const MetalSubpass& subpass = subpasses[subpassIndex];
        return subpass.colorFormats[attachmentIndex];
    }

    ImageFormat MetalRenderPass::GetSubpassDepthAttachmentFormat(const size subpassIndex) const
    {
        return subpasses[subpassIndex].depthFormat;
    }

    bool MetalRenderPass::SubpassWritesDepthAttachment(const size subpassIndex) const
    {
        return subpasses[subpassIndex].writesDepthAttachment;
    }

    std::span<MTLRenderPassAttachmentDescriptor* const> MetalRenderPass::GetAttachmentReferences(const size attachmentIndex) const
    {
        return attachmentReferences[attachmentIndex];
    }

    /* --- DESTRUCTOR --- */

    MetalRenderPass::~MetalRenderPass()
    {
        for (const MetalSubpass& subpass : subpasses)
        {
            [subpass.renderPass release];
        }
    }

}
