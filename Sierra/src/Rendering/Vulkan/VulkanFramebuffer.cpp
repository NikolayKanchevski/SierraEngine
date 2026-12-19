//
// Created by Nikolay Kanchevski on 14.11.24.
//

#include "VulkanFramebuffer.h"

#include "VulkanImage.h"
#include "VulkanRenderPass.h"
#include "VulkanErrors.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    DeviceResult VulkanDevice::CreateFramebuffer(const FramebufferCreateInfo& createInfo, std::unique_ptr<Framebuffer>& outFramebuffer) const
    {
        if (const DeviceResult result = Device::CreateFramebuffer(createInfo, outFramebuffer); result != DeviceResult::Success)
            return result;

        std::unique_ptr<VulkanFramebuffer> vulkanFramebuffer(new VulkanFramebuffer());
        vulkanFramebuffer->name = createInfo.name;
        vulkanFramebuffer->device = this;
        vulkanFramebuffer->dimensions = createInfo.dimensions;

        const VulkanRenderPass& vulkanTemplateRenderPass = static_cast<const VulkanRenderPass&>(createInfo.templateRenderPass);
        if (createInfo.attachments.size() != vulkanTemplateRenderPass.GetSpecifiedAttachmentCount())
        {
            SR_ERROR("Cannot create framebuffer [{0}], as it specifies [{1}] attachments, while its template render pass [{2}] has [{3}]", createInfo.name, createInfo.attachments.size(), vulkanTemplateRenderPass.GetName(), vulkanTemplateRenderPass.GetSpecifiedAttachmentCount());
            return DeviceResult::InvalidCreateInfo;
        }

        std::vector<VkImageView> attachments(createInfo.attachments.size());
        vulkanFramebuffer->clearValues.resize(createInfo.attachments.size());

        for (size i = 0; i < createInfo.attachments.size(); i++)
        {
            const FramebufferAttachment& attachment = createInfo.attachments[i];

            const VulkanImage& vulkanImage = static_cast<const VulkanImage&>(attachment.image);

            const u32 attachmentIndex = static_cast<u32>(i);
            if (vulkanImage.GetSampling() != vulkanTemplateRenderPass.GetAttachmentSampling(attachmentIndex))
            {
                SR_ERROR("Cannot create framebuffer [{0}] using image [{1}] for attachment [{2}], as its sampling differs from that of the attachment in template render pass [{3}]", createInfo.name, attachment.image.GetName(), i, vulkanTemplateRenderPass.GetName());
                return DeviceResult::InvalidCreateInfo;
            }
            if (vulkanTemplateRenderPass.IsAttachmentResolved(attachmentIndex) && attachment.resolveImage == nullptr)
            {
                SR_ERROR("Cannot create framebuffer [{0}], as attachment [{1}] is a multisampled color attachment, which template render pass [{2}] renders to, so it must specify a resolve image", createInfo.name, i, vulkanTemplateRenderPass.GetName());
                return DeviceResult::InvalidCreateInfo;
            }
            if (!vulkanTemplateRenderPass.IsAttachmentResolved(attachmentIndex) && attachment.resolveImage != nullptr)
            {
                SR_ERROR("Cannot create framebuffer [{0}], as attachment [{1}] specifies a resolve image, but only multisampled color attachments, which template render pass [{2}] renders to, can be resolved", createInfo.name, i, vulkanTemplateRenderPass.GetName());
                return DeviceResult::InvalidCreateInfo;
            }

            attachments[i] = vulkanImage.GetVulkanImageView();
            if (vulkanImage.IsSwapchainImage()) vulkanFramebuffer->swapchainImages.emplace_back(&vulkanImage);

            const bool depthAttachment = IsImageFormatDepth(vulkanImage.GetFormat());
            if (depthAttachment)
            {
                vulkanFramebuffer->clearValues[i].depthStencil = { .depth = attachment.clearValue.depth, .stencil = 0 };
            }
            else
            {
                vulkanFramebuffer->clearValues[i].color.float32[0] = attachment.clearValue.color.floatingPoint[0];
                vulkanFramebuffer->clearValues[i].color.float32[1] = attachment.clearValue.color.floatingPoint[1];
                vulkanFramebuffer->clearValues[i].color.float32[2] = attachment.clearValue.color.floatingPoint[2];
                vulkanFramebuffer->clearValues[i].color.float32[3] = attachment.clearValue.color.floatingPoint[3];
            }

            if (attachment.resolveImage != nullptr)
            {
                const VulkanImage& vulkanResolveImage = static_cast<const VulkanImage&>(*attachment.resolveImage);

                attachments.emplace_back(vulkanResolveImage.GetVulkanImageView());

                if (depthAttachment)
                {
                    vulkanFramebuffer->clearValues[i].depthStencil = { .depth = attachment.clearValue.depth, .stencil = 0 };
                }
                else
                {
                    vulkanFramebuffer->clearValues[i].color.float32[0] = attachment.clearValue.color.floatingPoint[0];
                    vulkanFramebuffer->clearValues[i].color.float32[1] = attachment.clearValue.color.floatingPoint[1];
                    vulkanFramebuffer->clearValues[i].color.float32[2] = attachment.clearValue.color.floatingPoint[2];
                    vulkanFramebuffer->clearValues[i].color.float32[3] = attachment.clearValue.color.floatingPoint[3];
                }
            }
        }

        const VkFramebufferCreateInfo framebufferCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
            .renderPass = vulkanTemplateRenderPass.GetVulkanRenderPass(),
            .attachmentCount = static_cast<u32>(attachments.size()),
            .pAttachments = attachments.data(),
            .width = createInfo.dimensions.width,
            .height = createInfo.dimensions.height,
            .layers = 1
        };

        // Create framebuffer
        if (const VkResult result = GetFunctionTable().vkCreateFramebuffer(GetVulkanDevice(), &framebufferCreateInfo, nullptr, &vulkanFramebuffer->framebuffer); result != VK_SUCCESS)
        {
            HandleVulkanResult(result, SR_FORMAT("Could not create framebuffer [{0}]", createInfo.name));
            return VkResultToDeviceResult(result);
        }
        SetResourceName(vulkanFramebuffer->framebuffer, VK_OBJECT_TYPE_FRAMEBUFFER, createInfo.name);

        // Every subpass with inputs reads them through a descriptor set pointing to this framebuffer's attachments
        u32 inputSubpassCount = 0;
        u32 inputCount = 0;
        for (u32 i = 0; i < vulkanTemplateRenderPass.GetSubpassCount(); i++)
        {
            const size subpassInputCount = vulkanTemplateRenderPass.GetSubpassInputs(i).size();
            inputSubpassCount += subpassInputCount != 0;
            inputCount += static_cast<u32>(subpassInputCount);
        }
        if (inputCount == 0)
        {
            outFramebuffer = std::move(vulkanFramebuffer);
            return DeviceResult::Success;
        }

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

        if (const VkResult result = GetFunctionTable().vkCreateDescriptorPool(GetVulkanDevice(), &descriptorPoolCreateInfo, nullptr, &vulkanFramebuffer->inputDescriptorPool); result != VK_SUCCESS)
        {
            HandleVulkanResult(result, SR_FORMAT("Could not create input descriptor pool of framebuffer [{0}]", createInfo.name));
            return VkResultToDeviceResult(result);
        }
        SetResourceName(vulkanFramebuffer->inputDescriptorPool, VK_OBJECT_TYPE_DESCRIPTOR_POOL, SR_FORMAT("Input descriptor pool of framebuffer [{0}]", createInfo.name));

        vulkanFramebuffer->inputDescriptorSets.resize(vulkanTemplateRenderPass.GetSubpassCount());
        for (u32 i = 0; i < vulkanTemplateRenderPass.GetSubpassCount(); i++)
        {
            const std::span<const u32> inputs = vulkanTemplateRenderPass.GetSubpassInputs(i);
            if (inputs.empty()) continue;

            VkDescriptorSetLayout descriptorSetLayout = vulkanTemplateRenderPass.GetSubpassInputDescriptorSetLayout(i);
            const VkDescriptorSetAllocateInfo descriptorSetAllocateInfo
            {
                .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
                .descriptorPool = vulkanFramebuffer->inputDescriptorPool,
                .descriptorSetCount = 1,
                .pSetLayouts = &descriptorSetLayout
            };

            if (const VkResult result = GetFunctionTable().vkAllocateDescriptorSets(GetVulkanDevice(), &descriptorSetAllocateInfo, &vulkanFramebuffer->inputDescriptorSets[i]); result != VK_SUCCESS)
            {
                HandleVulkanResult(result, SR_FORMAT("Could not allocate input descriptor set of subpass [{0}] of framebuffer [{1}]", i, createInfo.name));
                return VkResultToDeviceResult(result);
            }
            SetResourceName(vulkanFramebuffer->inputDescriptorSets[i], VK_OBJECT_TYPE_DESCRIPTOR_SET, SR_FORMAT("Input descriptor set of subpass [{0}] of framebuffer [{1}]", i, createInfo.name));

            // Layout must match the one the render pass references inputs with
            std::vector<VkDescriptorImageInfo> imageInfos(inputs.size());
            for (size j = 0; j < inputs.size(); j++)
            {
                imageInfos[j] = { .sampler = VK_NULL_HANDLE, .imageView = attachments[inputs[j]], .imageLayout = vulkanTemplateRenderPass.GetSubpassInputLayouts(i)[j] };
            }

            const VkWriteDescriptorSet writeDescriptorSet
            {
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .dstSet = vulkanFramebuffer->inputDescriptorSets[i],
                .dstBinding = 0,
                .dstArrayElement = 0,
                .descriptorCount = static_cast<u32>(imageInfos.size()),
                .descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT,
                .pImageInfo = imageInfos.data()
            };
            GetFunctionTable().vkUpdateDescriptorSets(GetVulkanDevice(), 1, &writeDescriptorSet, 0, nullptr);
        }

        outFramebuffer = std::move(vulkanFramebuffer);
        return DeviceResult::Success;
    }

    /* --- DESTRUCTOR --- */

    VulkanFramebuffer::~VulkanFramebuffer()
    {
        if (inputDescriptorPool != VK_NULL_HANDLE) device->GetFunctionTable().vkDestroyDescriptorPool(device->GetVulkanDevice(), inputDescriptorPool, nullptr);
        device->GetFunctionTable().vkDestroyFramebuffer(device->GetVulkanDevice(), framebuffer, nullptr);
    }

}