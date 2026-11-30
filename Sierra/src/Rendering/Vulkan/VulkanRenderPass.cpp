//
// Created by Nikolay Kanchevski on 10.12.23.
//

#include "VulkanRenderPass.h"

#include "VulkanImage.h"
#include "VulkanErrorHandler.h"

namespace Sierra
{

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
        : VulkanResource(createInfo.name), RenderPass(createInfo), device(&givenDevice), subpassCount(createInfo.subpassDescriptions.size())
    {
        // Set attachment descriptions
        std::vector<VkAttachmentDescription> attachmentDescriptions(createInfo.attachments.size());
        attachmentDescriptions.reserve(createInfo.attachments.size() * 2); // NOTE: We are reserving twice the space, so we can potentially put resolve attachments at back without reallocating and invalidating pointer connections

        // Index of the multisampled description of every multisampled attachment, which are appended after all others, in the order of the attachments they belong to (as framebuffers do with their resolve images)
        std::vector<uint32> multisampledAttachmentIndices(createInfo.attachments.size(), 0);
        for (size i = 0; i < createInfo.attachments.size(); i++)
        {
            const RenderPassAttachment& attachment = createInfo.attachments[i];

            // Set up render pass attachment of output image
            VkAttachmentDescription& attachmentDescription = attachmentDescriptions[i];
            attachmentDescription.format = ImageFormatToVkFormat(attachment.format);
            attachmentDescription.samples = VK_SAMPLE_COUNT_1_BIT;
            attachmentDescription.loadOp = AttachmentLoadOperationToVkAttachmentLoadOp(attachment.loadOperation);
            attachmentDescription.storeOp = AttachmentStoreOperationToVkAttachmentStoreOp(attachment.storeOperation);
            attachmentDescription.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            attachmentDescription.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            attachmentDescription.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

            const bool depthAttachment = IsImageFormatDepth(attachment.format);
            attachmentDescription.finalLayout = depthAttachment ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

            colorAttachmentCount += !depthAttachment;
            hasDepthAttachment = hasDepthAttachment || depthAttachment;

            if (attachment.sampling != ImageSampling::x1)
            {
                multisampledAttachmentIndices[i] = static_cast<uint32>(attachmentDescriptions.size());
                VkAttachmentDescription& resolveAttachmentDescription = attachmentDescriptions.emplace_back();
                resolveAttachmentDescription.format = attachmentDescription.format;
                resolveAttachmentDescription.samples = ImageSamplingToVkSampleCountFlags(attachment.sampling);
                resolveAttachmentDescription.loadOp = attachmentDescription.loadOp;
                resolveAttachmentDescription.storeOp = attachmentDescription.storeOp;
                resolveAttachmentDescription.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
                resolveAttachmentDescription.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
                resolveAttachmentDescription.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
                resolveAttachmentDescription.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

                // In order to resolve an image, it must be in VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL layout
                attachmentDescription.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            }
        }

        // Allocate subpass descriptions
        std::vector<VkSubpassDescription> subpassDescriptions(subpassCount);

        // Allocate attachment references (a vector for every attachment type, for every subpass)
        std::vector<std::vector<VkAttachmentReference>> colorAttachmentReferences(subpassCount);
        std::vector<std::vector<VkAttachmentReference>> resolveAttachmentReferences(subpassCount);
        std::vector<std::vector<VkAttachmentReference>> inputAttachmentReferences(subpassCount);

        // Only subpasses rendering to the depth attachment reference it as such, as others may take it as an input, which requires a different layout
        std::vector<VkAttachmentReference> depthAttachmentReferences(subpassCount, { .attachment = VK_ATTACHMENT_UNUSED, .layout = VK_IMAGE_LAYOUT_UNDEFINED });
        subpasses.resize(subpassCount);

        // Set subpass descriptions
        for (size i = 0; i < subpassCount; i++)
        {
            const SubpassDescription& subpass = createInfo.subpassDescriptions[i];
            subpassDescriptions[i].pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;

            // Create render target attachment references (they live in the outer scope, in the attachment references vectors, so they are not deallocated after the loop)
            for (const uint32 renderTargetIndex : subpass.renderTargets)
            {
                const RenderPassAttachment& renderTarget = createInfo.attachments[renderTargetIndex];

                // Check attachment type, then create and assign a VkAttachmentReference
                const bool depthAttachment = IsImageFormatDepth(renderTarget.format);
                if (!depthAttachment)
                {
                    // Multisampled attachments are drawn to through their multisampled description, and then resolved into their own one
                    const uint32 colorAttachmentIndex = renderTarget.sampling != ImageSampling::x1 ? multisampledAttachmentIndices[renderTargetIndex] : renderTargetIndex;
                    colorAttachmentReferences[i].push_back({ .attachment = colorAttachmentIndex, .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL });
                }
                else
                {
                    depthAttachmentReferences[i] = { .attachment = renderTargetIndex, .layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL };
                    subpasses[i].hasDepthAttachment = true;
                    writesToDepthAttachment = true;
                }

                if (renderTarget.sampling != ImageSampling::x1)
                {
                    resolveAttachmentReferences[i].push_back({ .attachment = renderTargetIndex, .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL });
                }
            }

            // Create input attachment references
            for (const uint32 inputIndex : subpass.inputs)
            {
                inputAttachmentReferences[i].push_back({ .attachment = inputIndex, .layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL });
            }
            subpasses[i].inputs.assign(subpass.inputs.begin(), subpass.inputs.end());

            // Reference subpass attachments
            subpassDescriptions[i].inputAttachmentCount = static_cast<uint32>(inputAttachmentReferences[i].size());
            subpassDescriptions[i].pInputAttachments = inputAttachmentReferences[i].data();
            subpassDescriptions[i].colorAttachmentCount = static_cast<uint32>(colorAttachmentReferences[i].size());
            subpassDescriptions[i].pColorAttachments = colorAttachmentReferences[i].data();
            subpassDescriptions[i].pDepthStencilAttachment = subpasses[i].hasDepthAttachment ? &depthAttachmentReferences[i] : nullptr;
            subpassDescriptions[i].pResolveAttachments = resolveAttachmentReferences[i].data();

            subpasses[i].colorAttachmentCount = static_cast<uint32>(colorAttachmentReferences[i].size());
        }

        // Create subpass dependencies (one before the first subpass, one between every two consecutive ones, and one after the last)
        std::vector<VkSubpassDependency> subpassDependencies(subpassCount + 1);

        // Create entry dependency
        VkSubpassDependency& firstDependency = subpassDependencies.front();
        firstDependency.srcSubpass = VK_SUBPASS_EXTERNAL;
        firstDependency.dstSubpass = 0;
        firstDependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        firstDependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        firstDependency.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        firstDependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        firstDependency.dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

        // Create inner dependencies (by region, as attachments of previous subpasses are only read as inputs, at the pixel being shaded)
        for (size i = 1; i < subpassDependencies.size() - 1; i++)
        {
            subpassDependencies[i].srcSubpass = i - 1;
            subpassDependencies[i].dstSubpass = i;
            subpassDependencies[i].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
            subpassDependencies[i].dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
            subpassDependencies[i].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
            subpassDependencies[i].dstAccessMask = VK_ACCESS_INPUT_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
            subpassDependencies[i].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;
        }

        // Create exit dependency
        VkSubpassDependency& lastDependency = subpassDependencies.back();
        lastDependency.srcSubpass = subpassCount - 1;
        lastDependency.dstSubpass = VK_SUBPASS_EXTERNAL;
        lastDependency.srcStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        lastDependency.dstStageMask = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
        lastDependency.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        lastDependency.dstAccessMask = VK_ACCESS_NONE;
        lastDependency.dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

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
        for (size i = 0; i < subpassCount; i++)
        {
            Subpass& subpass = subpasses[i];
            if (subpass.inputs.empty()) continue;

            std::vector<VkDescriptorSetLayoutBinding> inputBindings(subpass.inputs.size());
            for (size j = 0; j < inputBindings.size(); j++)
            {
                inputBindings[j] = { .binding = static_cast<uint32>(j), .descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT };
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