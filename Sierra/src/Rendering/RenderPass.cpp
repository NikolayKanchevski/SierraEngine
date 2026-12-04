//
// Created by Nikolay Kanchevski on 10.12.23.
//

#include "RenderPass.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    RenderPass::RenderPass(const RenderPassCreateInfo& createInfo)
    {
        SR_THROW_IF(createInfo.name.empty(), InvalidValueError("Cannot create render pass, as specified name must not be empty"));
        SR_THROW_IF(createInfo.attachments.empty(), InvalidValueError(SR_FORMAT("Cannot create render pass [{0}], as specified attachments must not be empty", createInfo.name)));
        SR_THROW_IF(createInfo.subpassDescriptions.empty(), InvalidValueError(SR_FORMAT("Cannot create render pass [{0}], as specified subpass descriptions must not be empty", createInfo.name)));

        const uint32 attachmentCount = static_cast<uint32>(createInfo.attachments.size());
        std::vector<bool> attachmentsReferenced(attachmentCount, false);

        for (uint32 i = 0; i < createInfo.subpassDescriptions.size(); i++)
        {
            const SubpassDescription& subpass = createInfo.subpassDescriptions[i];

            const auto ValidateAttachmentIndex = [&createInfo, attachmentCount, i](const uint32 attachmentIndex, const std::string_view usage) -> void
            {
                SR_THROW_IF(attachmentIndex >= attachmentCount, ValueOutOfRangeError(SR_FORMAT("Cannot create render pass [{0}], as {1} [{2}] of subpass [{3}] refers to a missing attachment", createInfo.name, usage, attachmentIndex, i), attachmentIndex, 0U, attachmentCount - 1));
            };

            std::optional<uint32> renderedDepthAttachment = std::nullopt;
            for (const uint32 renderTarget : subpass.outputs)
            {
                ValidateAttachmentIndex(renderTarget, "render target");
                SR_THROW_IF(std::ranges::count(subpass.outputs, renderTarget) > 1, InvalidValueError(SR_FORMAT("Cannot create render pass [{0}], as subpass [{1}] lists attachment [{2}] as a render target more than once", createInfo.name, i, renderTarget)));
                SR_THROW_IF(std::ranges::find(subpass.inputs, renderTarget) != subpass.inputs.end(), InvalidValueError(SR_FORMAT("Cannot create render pass [{0}], as subpass [{1}] both renders to attachment [{2}] and reads it as an input", createInfo.name, i, renderTarget)));

                if (!IsImageFormatDepth(createInfo.attachments[renderTarget].format)) continue;
                SR_THROW_IF(renderedDepthAttachment.has_value(), InvalidValueError(SR_FORMAT("Cannot create render pass [{0}], as subpass [{1}] renders to more than one depth attachment", createInfo.name, i)));
                renderedDepthAttachment = renderTarget;
            }

            for (const uint32 input : subpass.inputs)
            {
                ValidateAttachmentIndex(input, "input");
                SR_THROW_IF(std::ranges::count(subpass.inputs, input) > 1, InvalidValueError(SR_FORMAT("Cannot create render pass [{0}], as subpass [{1}] lists attachment [{2}] as an input more than once", createInfo.name, i, input)));
            }

            if (subpass.depthAttachment.has_value())
            {
                ValidateAttachmentIndex(*subpass.depthAttachment, "depth attachment");
                SR_THROW_IF(!IsImageFormatDepth(createInfo.attachments[*subpass.depthAttachment].format), InvalidValueError(SR_FORMAT("Cannot create render pass [{0}], as depth attachment [{1}] of subpass [{2}] is not of a depth format", createInfo.name, *subpass.depthAttachment, i)));
                SR_THROW_IF(renderedDepthAttachment.has_value() && *renderedDepthAttachment != *subpass.depthAttachment, InvalidValueError(SR_FORMAT("Cannot create render pass [{0}], as subpass [{1}] renders to depth attachment [{2}], which differs from its specified depth attachment [{3}]", createInfo.name, i, *renderedDepthAttachment, *subpass.depthAttachment)));
            }

            const auto ValidateFirstUse = [&createInfo, &attachmentsReferenced, i](const uint32 attachmentIndex, const bool written) -> void
            {
                if (attachmentsReferenced[attachmentIndex]) return;
                attachmentsReferenced[attachmentIndex] = true;
                SR_THROW_IF(!written && createInfo.attachments[attachmentIndex].loadOperation != RenderPassAttachmentLoadOperation::Load, InvalidValueError(SR_FORMAT("Cannot create render pass [{0}], as attachment [{1}] is only read by subpass [{2}], which is the first to use it, so its load operation must be [RenderPassAttachmentLoadOperation::Load]", createInfo.name, attachmentIndex, i)));
            };

            for (const uint32 renderTarget : subpass.outputs) ValidateFirstUse(renderTarget, true);
            if (subpass.depthAttachment.has_value()) ValidateFirstUse(*subpass.depthAttachment, false);
            for (const uint32 input : subpass.inputs) ValidateFirstUse(input, false);
        }
    }

}