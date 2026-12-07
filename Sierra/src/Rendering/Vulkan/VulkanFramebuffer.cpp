//
// Created by Nikolay Kanchevski on 14.11.24.
//

#include "VulkanFramebuffer.h"

#include "VulkanImage.h"
#include "VulkanRenderPass.h"
#include "VulkanErrorHandler.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    VulkanFramebuffer::VulkanFramebuffer(const VulkanDevice& givenDevice, const FramebufferCreateInfo& createInfo)
        : Framebuffer(createInfo), VulkanResource(createInfo.name), device(&givenDevice), dimensions(createInfo.dimensions)
    {
        SR_THROW_IF(createInfo.dimensions.width > device->GetLimits().maxFramebufferWidth, ValueOutOfRangeError(SR_FORMAT("Cannot create framebuffer [{0}], as specified width is exceeds device [{1}]'s max framebuffer width - use Device::GetLimits() to query limits", createInfo.name, device->GetName()), createInfo.dimensions.width, 1U, device->GetLimits().maxFramebufferWidth));
        SR_THROW_IF(createInfo.dimensions.height > device->GetLimits().maxFramebufferHeight, ValueOutOfRangeError(SR_FORMAT("Cannot create framebuffer [{0}], as specified height is exceeds device [{1}]'s max framebuffer height - use Device::GetLimits() to query limits", createInfo.name, device->GetName()), createInfo.dimensions.height, 1U, device->GetLimits().maxFramebufferHeight));

        SR_THROW_IF(createInfo.templateRenderPass.GetBackendType() != RenderingBackendType::Vulkan, UnexpectedTypeError(SR_FORMAT("Cannot create framebuffer [{0}] using render pass [{1}] as template, as its backend type differs from [RenderingBackendType::Vulkan]", createInfo.name, createInfo.templateRenderPass.GetName())));
        const VulkanRenderPass& vulkanTemplateRenderPass = static_cast<const VulkanRenderPass&>(createInfo.templateRenderPass);
        SR_THROW_IF(createInfo.attachments.size() != vulkanTemplateRenderPass.GetSpecifiedAttachmentCount(), InvalidValueError(SR_FORMAT("Cannot create framebuffer [{0}], as it specifies [{1}] attachments, while its template render pass [{2}] has [{3}]", createInfo.name, createInfo.attachments.size(), vulkanTemplateRenderPass.GetName(), vulkanTemplateRenderPass.GetSpecifiedAttachmentCount())));

        std::vector<VkImageView> attachments(createInfo.attachments.size());
        clearValues.resize(createInfo.attachments.size());

        for (size i = 0; i < createInfo.attachments.size(); i++)
        {
            const FramebufferAttachment& attachment = createInfo.attachments[i];

            SR_THROW_IF(attachment.image.GetBackendType() != RenderingBackendType::Vulkan, UnexpectedTypeError(SR_FORMAT("Cannot create framebuffer [{0}] using image [{1}] for attachment [{2}], as its backend type differs from [RenderingBackendType::Vulkan]", createInfo.name, attachment.image.GetName(), i)));
            const VulkanImage& vulkanImage = static_cast<const VulkanImage&>(attachment.image);

            const uint32 attachmentIndex = static_cast<uint32>(i);
            SR_THROW_IF(vulkanImage.GetSampling() != vulkanTemplateRenderPass.GetAttachmentSampling(attachmentIndex), InvalidValueError(SR_FORMAT("Cannot create framebuffer [{0}] using image [{1}] for attachment [{2}], as its sampling differs from that of the attachment in template render pass [{3}]", createInfo.name, attachment.image.GetName(), i, vulkanTemplateRenderPass.GetName())));
            SR_THROW_IF(vulkanTemplateRenderPass.IsAttachmentResolved(attachmentIndex) && attachment.resolveImage == nullptr, InvalidValueError(SR_FORMAT("Cannot create framebuffer [{0}], as attachment [{1}] is a multisampled color attachment, which template render pass [{2}] renders to, so it must specify a resolve image", createInfo.name, i, vulkanTemplateRenderPass.GetName())));
            SR_THROW_IF(!vulkanTemplateRenderPass.IsAttachmentResolved(attachmentIndex) && attachment.resolveImage != nullptr, InvalidValueError(SR_FORMAT("Cannot create framebuffer [{0}], as attachment [{1}] specifies a resolve image, but only multisampled color attachments, which template render pass [{2}] renders to, can be resolved", createInfo.name, i, vulkanTemplateRenderPass.GetName())));

            attachments[i] = vulkanImage.GetVulkanImageView();
            if (vulkanImage.IsSwapchainImage()) swapchainImages.emplace_back(&vulkanImage);

            const bool depthAttachment = IsImageFormatDepth(vulkanImage.GetFormat());
            if (depthAttachment)
            {
                clearValues[i].depthStencil = { .depth = attachment.clearValue.depth.value, .stencil = 0 };
            }
            else
            {
                clearValues[i].color.float32[0] = attachment.clearValue.color.floatingPoint[0];
                clearValues[i].color.float32[1] = attachment.clearValue.color.floatingPoint[1];
                clearValues[i].color.float32[2] = attachment.clearValue.color.floatingPoint[2];
                clearValues[i].color.float32[3] = attachment.clearValue.color.floatingPoint[3];
            }

            if (attachment.resolveImage != nullptr)
            {
                SR_THROW_IF(attachment.resolveImage->GetBackendType() != RenderingBackendType::Vulkan, UnexpectedTypeError(SR_FORMAT("Cannot create framebuffer [{0}] using image [{1}] for resolve of attachment [{2}], as its backend type differs from [RenderingBackendType::Vulkan]", createInfo.name, attachment.resolveImage->GetName(), i)));
                const VulkanImage& vulkanResolveImage = static_cast<const VulkanImage&>(*attachment.resolveImage);

                attachments.emplace_back(vulkanResolveImage.GetVulkanImageView());

                if (depthAttachment)
                {
                    clearValues[i].depthStencil = { .depth = attachment.clearValue.depth.value, .stencil = 0 };
                }
                else
                {
                    clearValues[i].color.float32[0] = attachment.clearValue.color.floatingPoint[0];
                    clearValues[i].color.float32[1] = attachment.clearValue.color.floatingPoint[1];
                    clearValues[i].color.float32[2] = attachment.clearValue.color.floatingPoint[2];
                    clearValues[i].color.float32[3] = attachment.clearValue.color.floatingPoint[3];
                }
            }
        }

        const VkFramebufferCreateInfo framebufferCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
            .renderPass = vulkanTemplateRenderPass.GetVulkanRenderPass(),
            .attachmentCount = static_cast<uint32>(attachments.size()),
            .pAttachments = attachments.data(),
            .width = createInfo.dimensions.width,
            .height = createInfo.dimensions.height,
            .layers = 1
        };

        // Create framebuffer
        VkResult result = device->GetFunctionTable().vkCreateFramebuffer(device->GetVulkanDevice(), &framebufferCreateInfo, nullptr, &framebuffer);
        if (result != VK_SUCCESS) HandleVulkanError(result, SR_FORMAT("Could not create framebuffer [{0}]", createInfo.name));
        device->SetResourceName(framebuffer, VK_OBJECT_TYPE_FRAMEBUFFER, createInfo.name);

        // Every subpass with inputs reads them through a descriptor set pointing to this framebuffer's attachments
        uint32 inputSubpassCount = 0;
        uint32 inputCount = 0;
        for (uint32 i = 0; i < vulkanTemplateRenderPass.GetSubpassCount(); i++)
        {
            const size subpassInputCount = vulkanTemplateRenderPass.GetSubpassInputs(i).size();
            inputSubpassCount += subpassInputCount != 0;
            inputCount += static_cast<uint32>(subpassInputCount);
        }
        if (inputCount == 0) return;

        const VkDescriptorPoolSize descriptorPoolSize
        {
            .type = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT,
            .descriptorCount = inputCount
        };

        const VkDescriptorPoolCreateInfo descriptorPoolCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
            .maxSets = inputSubpassCount,
            .poolSizeCount = 1,
            .pPoolSizes = &descriptorPoolSize
        };

        result = device->GetFunctionTable().vkCreateDescriptorPool(device->GetVulkanDevice(), &descriptorPoolCreateInfo, nullptr, &inputDescriptorPool);
        if (result != VK_SUCCESS) HandleVulkanError(result, SR_FORMAT("Could not create input descriptor pool of framebuffer [{0}]", createInfo.name));
        device->SetResourceName(inputDescriptorPool, VK_OBJECT_TYPE_DESCRIPTOR_POOL, SR_FORMAT("Input descriptor pool of framebuffer [{0}]", createInfo.name));

        inputDescriptorSets.resize(vulkanTemplateRenderPass.GetSubpassCount());
        for (uint32 i = 0; i < vulkanTemplateRenderPass.GetSubpassCount(); i++)
        {
            const std::span<const uint32> inputs = vulkanTemplateRenderPass.GetSubpassInputs(i);
            if (inputs.empty()) continue;

            VkDescriptorSetLayout descriptorSetLayout = vulkanTemplateRenderPass.GetSubpassInputDescriptorSetLayout(i);
            const VkDescriptorSetAllocateInfo descriptorSetAllocateInfo
            {
                .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
                .descriptorPool = inputDescriptorPool,
                .descriptorSetCount = 1,
                .pSetLayouts = &descriptorSetLayout
            };

            result = device->GetFunctionTable().vkAllocateDescriptorSets(device->GetVulkanDevice(), &descriptorSetAllocateInfo, &inputDescriptorSets[i]);
            if (result != VK_SUCCESS) HandleVulkanError(result, SR_FORMAT("Could not allocate input descriptor set of subpass [{0}] of framebuffer [{1}]", i, createInfo.name));
            device->SetResourceName(inputDescriptorSets[i], VK_OBJECT_TYPE_DESCRIPTOR_SET, SR_FORMAT("Input descriptor set of subpass [{0}] of framebuffer [{1}]", i, createInfo.name));

            // Layout must match the one the render pass references inputs with
            std::vector<VkDescriptorImageInfo> imageInfos(inputs.size());
            for (size j = 0; j < inputs.size(); j++)
            {
                SR_THROW_IF(inputs[j] >= createInfo.attachments.size(), ValueOutOfRangeError(SR_FORMAT("Cannot create framebuffer [{0}], as input [{1}] of subpass [{2}] of its template render pass [{3}] refers to a missing attachment", createInfo.name, j, i, vulkanTemplateRenderPass.GetName()), inputs[j], uint32(0), static_cast<uint32>(createInfo.attachments.size()) - 1));
                imageInfos[j] = { .sampler = VK_NULL_HANDLE, .imageView = attachments[inputs[j]], .imageLayout = vulkanTemplateRenderPass.GetSubpassInputLayouts(i)[j] };
            }

            const VkWriteDescriptorSet writeDescriptorSet
            {
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .dstSet = inputDescriptorSets[i],
                .dstBinding = 0,
                .dstArrayElement = 0,
                .descriptorCount = static_cast<uint32>(imageInfos.size()),
                .descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT,
                .pImageInfo = imageInfos.data()
            };
            device->GetFunctionTable().vkUpdateDescriptorSets(device->GetVulkanDevice(), 1, &writeDescriptorSet, 0, nullptr);
        }
    }

    /* --- DESTRUCTOR --- */

    VulkanFramebuffer::~VulkanFramebuffer() noexcept
    {
        if (inputDescriptorPool != VK_NULL_HANDLE) device->GetFunctionTable().vkDestroyDescriptorPool(device->GetVulkanDevice(), inputDescriptorPool, nullptr);
        device->GetFunctionTable().vkDestroyFramebuffer(device->GetVulkanDevice(), framebuffer, nullptr);
    }

}