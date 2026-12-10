//
// Created by Nikolay Kanchevski on 10.12.23.
//

#include "RenderPass.h"

#include "Device.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    DeviceResult Device::CreateRenderPass(const RenderPassCreateInfo& createInfo, std::unique_ptr<RenderPass>&) const
    {
        const auto Invalid = [&createInfo]<typename... Args>(const fmt::format_string<Args...> reason, Args&&... arguments) -> DeviceResult
        {
            SR_ERROR("Cannot create render pass [{0}], as {1}", createInfo.name, fmt::format(reason, std::forward<Args>(arguments)...));
            return DeviceResult::InvalidCreateInfo;
        };

        if (createInfo.attachments.empty()) return Invalid("its attachments must not be empty");
        if (createInfo.subpassDescriptions.empty()) return Invalid("its subpass descriptions must not be empty");

        const u32 attachmentCount = static_cast<u32>(createInfo.attachments.size());
        std::vector<bool> attachmentsReferenced(attachmentCount, false);

        for (u32 i = 0; i < createInfo.subpassDescriptions.size(); i++)
        {
            const SubpassDescription& subpass = createInfo.subpassDescriptions[i];

            std::optional<u32> renderedDepthAttachment = std::nullopt;
            for (const u32 renderTarget : subpass.outputs)
            {
                if (renderTarget >= attachmentCount) return Invalid("render target [{0}] of subpass [{1}] refers to a missing attachment", renderTarget, i);
                if (std::ranges::count(subpass.outputs, renderTarget) > 1) return Invalid("subpass [{0}] lists attachment [{1}] as a render target more than once", i, renderTarget);
                if (std::ranges::contains(subpass.inputs, renderTarget)) return Invalid("subpass [{0}] both renders to attachment [{1}] and reads it as an input", i, renderTarget);

                if (!IsImageFormatDepth(createInfo.attachments[renderTarget].format)) continue;
                if (renderedDepthAttachment.has_value()) return Invalid("subpass [{0}] renders to more than one depth attachment", i);
                renderedDepthAttachment = renderTarget;
            }

            for (const u32 input : subpass.inputs)
            {
                if (input >= attachmentCount) return Invalid("input [{0}] of subpass [{1}] refers to a missing attachment", input, i);
                if (std::ranges::count(subpass.inputs, input) > 1) return Invalid("subpass [{0}] lists attachment [{1}] as an input more than once", i, input);
            }

            if (subpass.depthAttachment.has_value())
            {
                if (*subpass.depthAttachment >= attachmentCount) return Invalid("depth attachment [{0}] of subpass [{1}] refers to a missing attachment", *subpass.depthAttachment, i);
                if (!IsImageFormatDepth(createInfo.attachments[*subpass.depthAttachment].format)) return Invalid("depth attachment [{0}] of subpass [{1}] is not of a depth format", *subpass.depthAttachment, i);
                if (renderedDepthAttachment.has_value() && *renderedDepthAttachment != *subpass.depthAttachment) return Invalid("subpass [{0}] renders to depth attachment [{1}], which differs from its depth attachment [{2}]", i, *renderedDepthAttachment, *subpass.depthAttachment);
            }

            // An attachment first used only for reading must keep its contents
            const auto IsFirstUseValid = [&createInfo, &attachmentsReferenced](const u32 attachmentIndex, const bool written) -> bool
            {
                if (attachmentsReferenced[attachmentIndex]) return true;
                attachmentsReferenced[attachmentIndex] = true;
                return written || createInfo.attachments[attachmentIndex].loadOperation == RenderPassAttachmentLoadOperation::Load;
            };

            for (const u32 renderTarget : subpass.outputs) static_cast<void>(IsFirstUseValid(renderTarget, true));
            if (subpass.depthAttachment.has_value() && !IsFirstUseValid(*subpass.depthAttachment, false)) return Invalid("attachment [{0}] is first used by subpass [{1}] only for reading, so its load operation must be [RenderPassAttachmentLoadOperation::Load]", *subpass.depthAttachment, i);
            for (const u32 input : subpass.inputs)
            {
                if (!IsFirstUseValid(input, false)) return Invalid("attachment [{0}] is first used by subpass [{1}] only for reading, so its load operation must be [RenderPassAttachmentLoadOperation::Load]", input, i);
            }
        }

        return DeviceResult::Success;
    }

}