//
// Created by Nikolay Kanchevski on 10.12.23.
//

#include "VulkanRenderPass.h"

#include "VulkanImage.h"
#include "VulkanErrorHandler.h"

namespace Sierra
{

    namespace
    {
        constexpr VkPipelineStageFlags DEPTH_TEST_STAGES = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        constexpr VkAccessFlags WRITE_ACCESS = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

        struct AttachmentUse
        {
            VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED;
            VkPipelineStageFlags stages = VK_PIPELINE_STAGE_NONE;
            VkAccessFlags access = VK_ACCESS_NONE;
        };

        // Covers the stages and accesses of every ImageCommandUsage mapping to the layout, so barriers recorded around render passes chain with their external dependencies
        [[nodiscard]] AttachmentUse GetExternalUse(const VkImageLayout layout) noexcept
        {
            switch (layout)
            {
                case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:          return { layout, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT };
                case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:  return { layout, DEPTH_TEST_STAGES, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT };
                case VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL:   return { layout, DEPTH_TEST_STAGES, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT };
                case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:          return { layout, VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT };
                default:                                                break;
            }

            return { layout, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_ACCESS_NONE };
        }

        void AddSubpassDependency(std::vector<VkSubpassDependency>& dependencies, const uint32 sourceSubpass, const uint32 destinationSubpass, const AttachmentUse& sourceUse, const AttachmentUse& destinationUse)
        {
            auto iterator = std::ranges::find_if(dependencies, [sourceSubpass, destinationSubpass](const VkSubpassDependency& dependency) -> bool { return dependency.srcSubpass == sourceSubpass && dependency.dstSubpass == destinationSubpass; });
            if (iterator == dependencies.end())
            {
                // Subpasses only ever access attachments at the pixel being shaded, unlike commands outside of the render pass
                const bool internal = sourceSubpass != VK_SUBPASS_EXTERNAL && destinationSubpass != VK_SUBPASS_EXTERNAL;
                iterator = dependencies.insert(dependencies.end(), VkSubpassDependency { .srcSubpass = sourceSubpass, .dstSubpass = destinationSubpass, .dependencyFlags = internal ? VkDependencyFlags(VK_DEPENDENCY_BY_REGION_BIT) : VkDependencyFlags(0) });
            }

            iterator->srcStageMask |= sourceUse.stages;
            iterator->dstStageMask |= destinationUse.stages;
            iterator->srcAccessMask |= sourceUse.access & WRITE_ACCESS;
            iterator->dstAccessMask |= destinationUse.access;
        }
    }

    /* --- CONVERSIONS --- */

    VkAttachmentLoadOp AttachmentLoadOperationToVkAttachmentLoadOp(const RenderPassAttachmentLoadOperation loadOperation) noexcept
    {
        switch (loadOperation)
        {
            case RenderPassAttachmentLoadOperation::Clear:        return VK_ATTACHMENT_LOAD_OP_CLEAR;
            case RenderPassAttachmentLoadOperation::Load:         return VK_ATTACHMENT_LOAD_OP_LOAD;
        }

        return VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    }

    VkAttachmentStoreOp AttachmentStoreOperationToVkAttachmentStoreOp(const RenderPassAttachmentStoreOperation storeOperation) noexcept
    {
        switch (storeOperation)
        {
            case RenderPassAttachmentStoreOperation::Store:       return VK_ATTACHMENT_STORE_OP_STORE;
            case RenderPassAttachmentStoreOperation::Discard:     return VK_ATTACHMENT_STORE_OP_DONT_CARE;
        }

        return VK_ATTACHMENT_STORE_OP_DONT_CARE;
    }

    /* --- CONSTRUCTORS --- */

    VulkanRenderPass::VulkanRenderPass(const VulkanDevice& givenDevice, const RenderPassCreateInfo& createInfo)
        : RenderPass(createInfo), VulkanResource(createInfo.name), device(&givenDevice)
    {
        const uint32 attachmentCount = static_cast<uint32>(createInfo.attachments.size());
        const uint32 subpassCount = static_cast<uint32>(createInfo.subpassDescriptions.size());

        // Descriptions of resolve images follow those of all attachments, in the order of the attachments they belong to, just like framebuffers order their images
        attachments.resize(attachmentCount);
        std::vector<uint32> resolveDescriptionIndices(attachmentCount, VK_ATTACHMENT_UNUSED);
        std::vector<uint32> descriptionAttachmentIndices(attachmentCount);
        for (uint32 i = 0; i < attachmentCount; i++)
        {
            const RenderPassAttachment& attachment = createInfo.attachments[i];
            const bool depthAttachment = IsImageFormatDepth(attachment.format);

            colorAttachmentCount += !depthAttachment;
            hasDepthAttachment = hasDepthAttachment || depthAttachment;

            const bool renderedTo = std::ranges::any_of(createInfo.subpassDescriptions, [i](const SubpassDescription& subpass) -> bool { return std::ranges::find(subpass.outputs, i) != subpass.outputs.end(); });
            attachments[i] = { .sampling = attachment.sampling, .resolved = !depthAttachment && attachment.sampling != ImageSampling::x1 && renderedTo };

            descriptionAttachmentIndices[i] = i;
            if (attachments[i].resolved)
            {
                resolveDescriptionIndices[i] = static_cast<uint32>(descriptionAttachmentIndices.size());
                descriptionAttachmentIndices.push_back(i);
            }
        }
        const uint32 descriptionCount = static_cast<uint32>(descriptionAttachmentIndices.size());

        // Determine how every subpass uses each attachment description
        std::vector<std::vector<std::optional<AttachmentUse>>> uses(subpassCount, std::vector<std::optional<AttachmentUse>>(descriptionCount));
        std::vector<std::optional<uint32>> subpassDepthAttachments(subpassCount);
        subpasses.resize(subpassCount);

        for (uint32 i = 0; i < subpassCount; i++)
        {
            const SubpassDescription& subpassDescription = createInfo.subpassDescriptions[i];
            Subpass& subpass = subpasses[i];

            subpassDepthAttachments[i] = subpassDescription.depthAttachment;
            for (const uint32 renderTarget : subpassDescription.outputs)
            {
                if (IsImageFormatDepth(createInfo.attachments[renderTarget].format))
                {
                    subpassDepthAttachments[i] = renderTarget;
                    subpass.writesDepthAttachment = true;
                    continue;
                }

                uses[i][renderTarget] = { VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT };
                if (attachments[renderTarget].resolved) uses[i][resolveDescriptionIndices[renderTarget]] = { VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT };
                subpass.colorAttachmentCount++;
            }

            if (subpassDepthAttachments[i].has_value())
            {
                subpass.hasDepthAttachment = true;
                writesToDepthAttachment = writesToDepthAttachment || subpass.writesDepthAttachment;

                if (subpass.writesDepthAttachment) uses[i][*subpassDepthAttachments[i]] = { VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, DEPTH_TEST_STAGES, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT };
                else uses[i][*subpassDepthAttachments[i]] = { VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL, DEPTH_TEST_STAGES, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT };
            }

            // A read-only depth attachment may also be an input of the same subpass, in which case both references share its layout
            for (const uint32 input : subpassDescription.inputs)
            {
                std::optional<AttachmentUse>& use = uses[i][input];
                if (!use.has_value()) use = AttachmentUse { .layout = IsImageFormatDepth(createInfo.attachments[input].format) ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };

                use->stages |= VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
                use->access |= VK_ACCESS_INPUT_ATTACHMENT_READ_BIT;

                subpass.inputs.push_back(input);
                subpass.inputLayouts.push_back(use->layout);
            }
        }

        // Set attachment descriptions, and the dependencies and preserved attachments their uses require
        std::vector<VkAttachmentDescription> attachmentDescriptions(descriptionCount);
        std::vector<VkSubpassDependency> subpassDependencies;
        std::vector<std::vector<uint32>> preserveAttachments(subpassCount);

        for (uint32 i = 0; i < descriptionCount; i++)
        {
            const bool resolveDescription = i >= attachmentCount;
            const RenderPassAttachment& attachment = createInfo.attachments[descriptionAttachmentIndices[i]];
            const bool depthAttachment = IsImageFormatDepth(attachment.format);

            bool used = false;
            bool written = false;
            for (uint32 j = 0; j < subpassCount; j++)
            {
                if (!uses[j][i].has_value())
                    continue;

                used = true;
                written = written || (uses[j][i]->access & WRITE_ACCESS) != 0;
            }

            // Attachments must be in this layout when the render pass begins (unless their contents are not loaded), and are left in it once it ends
            VkImageLayout boundaryLayout = depthAttachment ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            if (used && !written) boundaryLayout = depthAttachment ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

            VkAttachmentDescription& attachmentDescription = attachmentDescriptions[i];
            attachmentDescription.format = ImageFormatToVkFormat(attachment.format);
            attachmentDescription.samples = resolveDescription ? VK_SAMPLE_COUNT_1_BIT : ImageSamplingToVkSampleCountFlags(attachment.sampling);
            attachmentDescription.loadOp = resolveDescription ? VK_ATTACHMENT_LOAD_OP_DONT_CARE : AttachmentLoadOperationToVkAttachmentLoadOp(attachment.loadOperation);
            attachmentDescription.storeOp = resolveDescription ? VK_ATTACHMENT_STORE_OP_STORE : AttachmentStoreOperationToVkAttachmentStoreOp(attachment.storeOperation);
            attachmentDescription.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            attachmentDescription.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            attachmentDescription.initialLayout = attachmentDescription.loadOp == VK_ATTACHMENT_LOAD_OP_LOAD || !used ? boundaryLayout : VK_IMAGE_LAYOUT_UNDEFINED;
            attachmentDescription.finalLayout = boundaryLayout;

            std::vector<uint32> usingSubpasses;
            for (uint32 j = 0; j < subpassCount; j++)
            {
                if (uses[j][i].has_value()) usingSubpasses.push_back(j);
            }

            // Load operations happen within the first subpass to use the attachment, and store ones (along with the transition to the final layout) within the last
            const bool loaded = attachmentDescription.loadOp == VK_ATTACHMENT_LOAD_OP_LOAD;
            const auto GetUse = [&](const size usingSubpassIndex) -> AttachmentUse
            {
                AttachmentUse use = *uses[usingSubpasses[usingSubpassIndex]][i];
                if (usingSubpassIndex == 0)
                {
                    use.stages |= depthAttachment ? VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT : VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
                    if (depthAttachment) use.access |= loaded ? VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT : VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
                    else use.access |= loaded ? VK_ACCESS_COLOR_ATTACHMENT_READ_BIT : VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
                }
                if (usingSubpassIndex == usingSubpasses.size() - 1)
                {
                    use.stages |= depthAttachment ? VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT : VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
                    use.access |= depthAttachment ? VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT : VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
                }
                return use;
            };

            std::optional<size> lastWritingUse = std::nullopt;
            for (size j = 0; j < usingSubpasses.size(); j++)
            {
                const AttachmentUse use = GetUse(j);
                if (j == 0)
                {
                    AddSubpassDependency(subpassDependencies, VK_SUBPASS_EXTERNAL, usingSubpasses[j], GetExternalUse(boundaryLayout), use);
                    if ((use.access & WRITE_ACCESS) != 0) lastWritingUse = j;
                    continue;
                }

                // Reads following reads in the same layout need no ordering among them, but still need ordering after the last write
                const AttachmentUse previousUse = GetUse(j - 1);
                if (((previousUse.access | use.access) & WRITE_ACCESS) != 0 || previousUse.layout != use.layout) AddSubpassDependency(subpassDependencies, usingSubpasses[j - 1], usingSubpasses[j], previousUse, use);
                else if (lastWritingUse.has_value()) AddSubpassDependency(subpassDependencies, usingSubpasses[*lastWritingUse], usingSubpasses[j], GetUse(*lastWritingUse), use);
                if ((use.access & WRITE_ACCESS) != 0) lastWritingUse = j;

                // Contents are otherwise undefined within subpasses, which do not use the attachment, between ones that do
                for (uint32 k = usingSubpasses[j - 1] + 1; k < usingSubpasses[j]; k++) preserveAttachments[k].push_back(i);
            }

            if (!usingSubpasses.empty())
            {
                AddSubpassDependency(subpassDependencies, usingSubpasses.back(), VK_SUBPASS_EXTERNAL, GetUse(usingSubpasses.size() - 1), GetExternalUse(boundaryLayout));
            }
        }

        // Set subpass descriptions (references live in the outer scope, so they outlive the loop)
        std::vector<VkSubpassDescription> subpassDescriptions(subpassCount);
        std::vector<std::vector<VkAttachmentReference>> colorAttachmentReferences(subpassCount);
        std::vector<std::vector<VkAttachmentReference>> resolveAttachmentReferences(subpassCount);
        std::vector<std::vector<VkAttachmentReference>> inputAttachmentReferences(subpassCount);
        std::vector<VkAttachmentReference> depthAttachmentReferences(subpassCount);

        for (uint32 i = 0; i < subpassCount; i++)
        {
            const SubpassDescription& subpassDescription = createInfo.subpassDescriptions[i];

            // Color attachments are referenced in the order the subpass lists them in, which is the one fragment shaders output to
            bool resolvesAttachments = false;
            for (const uint32 renderTarget : subpassDescription.outputs)
            {
                if (IsImageFormatDepth(createInfo.attachments[renderTarget].format)) continue;

                colorAttachmentReferences[i].push_back({ .attachment = renderTarget, .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL });
                resolveAttachmentReferences[i].push_back({ .attachment = resolveDescriptionIndices[renderTarget], .layout = attachments[renderTarget].resolved ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED });
                resolvesAttachments = resolvesAttachments || attachments[renderTarget].resolved;
            }

            for (const uint32 input : subpassDescription.inputs)
            {
                inputAttachmentReferences[i].push_back({ .attachment = input, .layout = uses[i][input]->layout });
            }

            if (subpassDepthAttachments[i].has_value())
            {
                depthAttachmentReferences[i] = { .attachment = *subpassDepthAttachments[i], .layout = uses[i][*subpassDepthAttachments[i]]->layout };
            }

            subpassDescriptions[i] = {
                .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
                .inputAttachmentCount = static_cast<uint32>(inputAttachmentReferences[i].size()),
                .pInputAttachments = inputAttachmentReferences[i].data(),
                .colorAttachmentCount = static_cast<uint32>(colorAttachmentReferences[i].size()),
                .pColorAttachments = colorAttachmentReferences[i].data(),
                .pResolveAttachments = resolvesAttachments ? resolveAttachmentReferences[i].data() : nullptr,
                .pDepthStencilAttachment = subpassDepthAttachments[i].has_value() ? &depthAttachmentReferences[i] : nullptr,
                .preserveAttachmentCount = static_cast<uint32>(preserveAttachments[i].size()),
                .pPreserveAttachments = preserveAttachments[i].data()
            };
        }

        // Set up render pass create info
        const VkRenderPassCreateInfo renderPassCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
            .attachmentCount = static_cast<uint32>(attachmentDescriptions.size()),
            .pAttachments = attachmentDescriptions.data(),
            .subpassCount = static_cast<uint32>(subpassDescriptions.size()),
            .pSubpasses = subpassDescriptions.data(),
            .dependencyCount = static_cast<uint32>(subpassDependencies.size()),
            .pDependencies = subpassDependencies.data()
        };

        // Create render pass
        VkResult result = device->GetFunctionTable().vkCreateRenderPass(device->GetVulkanDevice(), &renderPassCreateInfo, nullptr, &renderPass);
        if (result != VK_SUCCESS) HandleVulkanError(result, SR_FORMAT("Could not create render pass [{0}]", createInfo.name));
        device->SetResourceName(renderPass, VK_OBJECT_TYPE_RENDER_PASS, createInfo.name);

        // Inputs of a subpass are read through a descriptor set of their own, with one binding per input, in the order the subpass lists them (framebuffers allocate and write the sets)
        for (uint32 i = 0; i < subpassCount; i++)
        {
            Subpass& subpass = subpasses[i];
            if (subpass.inputs.empty()) continue;

            std::vector<VkDescriptorSetLayoutBinding> inputBindings(subpass.inputs.size());
            for (uint32 j = 0; j < inputBindings.size(); j++)
            {
                inputBindings[j] = { .binding = j, .descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT };
            }

            const VkDescriptorSetLayoutCreateInfo descriptorSetLayoutCreateInfo
            {
                .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
                .bindingCount = static_cast<uint32>(inputBindings.size()),
                .pBindings = inputBindings.data()
            };

            result = device->GetFunctionTable().vkCreateDescriptorSetLayout(device->GetVulkanDevice(), &descriptorSetLayoutCreateInfo, nullptr, &subpass.inputDescriptorSetLayout);
            if (result != VK_SUCCESS) HandleVulkanError(result, SR_FORMAT("Could not create input descriptor set layout of subpass [{0}] of render pass [{1}]", i, createInfo.name));
            device->SetResourceName(subpass.inputDescriptorSetLayout, VK_OBJECT_TYPE_DESCRIPTOR_SET_LAYOUT, SR_FORMAT("Input descriptor set layout of subpass [{0}] of render pass [{1}]", i, createInfo.name));
        }
    }

    /* --- DESTRUCTOR --- */

    VulkanRenderPass::~VulkanRenderPass() noexcept
    {
        for (const Subpass& subpass : subpasses)
        {
            if (subpass.inputDescriptorSetLayout != VK_NULL_HANDLE) device->GetFunctionTable().vkDestroyDescriptorSetLayout(device->GetVulkanDevice(), subpass.inputDescriptorSetLayout, nullptr);
        }
        device->GetFunctionTable().vkDestroyRenderPass(device->GetVulkanDevice(), renderPass, nullptr);
    }

}
