//
// Created by Nikolay Kanchevski on 10.12.23.
//

#pragma once

#include "../RenderPass.h"
#include "VulkanResource.h"

#include "VulkanDevice.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API VkAttachmentLoadOp AttachmentLoadOperationToVkAttachmentLoadOp(RenderPassAttachmentLoadOperation loadOperation);
    [[nodiscard]] SIERRA_API VkAttachmentStoreOp AttachmentStoreOperationToVkAttachmentStoreOp(RenderPassAttachmentStoreOperation storeOperation);

    class SIERRA_API VulkanRenderPass final : public RenderPass, public VulkanResource
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] u32 GetSubpassCount() const override { return static_cast<u32>(subpasses.size()); }

        [[nodiscard]] u32 GetColorAttachmentCount() const override { return colorAttachmentCount; }
        [[nodiscard]] bool HasDepthAttachment() const override { return hasDepthAttachment; }

        [[nodiscard]] VkRenderPass GetVulkanRenderPass() const { return renderPass; }
        [[nodiscard]] bool WritesToDepthAttachment() const { return writesToDepthAttachment; }

        [[nodiscard]] u32 GetSpecifiedAttachmentCount() const { return static_cast<u32>(attachments.size()); }
        [[nodiscard]] ImageSampling GetAttachmentSampling(const u32 attachmentIndex) const { return attachments[attachmentIndex].sampling; }
        [[nodiscard]] bool IsAttachmentResolved(const u32 attachmentIndex) const { return attachments[attachmentIndex].resolved; } // Multisampled color attachments, which get rendered to, are resolved into the resolve images framebuffers specify for them

        [[nodiscard]] u32 GetSubpassColorAttachmentCount(const u32 subpassIndex) const { return static_cast<u32>(subpasses[subpassIndex].colorAttachmentFormats.size()); }
        [[nodiscard]] ImageFormat GetSubpassColorAttachmentFormat(const u32 subpassIndex, const u32 attachmentIndex) const { return subpasses[subpassIndex].colorAttachmentFormats[attachmentIndex]; }
        [[nodiscard]] bool SubpassHasDepthAttachment(const u32 subpassIndex) const { return subpasses[subpassIndex].hasDepthAttachment; }
        [[nodiscard]] bool SubpassWritesDepthAttachment(const u32 subpassIndex) const { return subpasses[subpassIndex].writesDepthAttachment; }
        [[nodiscard]] std::span<const u32> GetSubpassInputs(const u32 subpassIndex) const { return subpasses[subpassIndex].inputs; }
        [[nodiscard]] std::span<const VkImageLayout> GetSubpassInputLayouts(const u32 subpassIndex) const { return subpasses[subpassIndex].inputLayouts; }
        [[nodiscard]] VkDescriptorSetLayout GetSubpassInputDescriptorSetLayout(const u32 subpassIndex) const { return subpasses[subpassIndex].inputDescriptorSetLayout; } // Null for subpasses without inputs

        /* --- DESTRUCTOR --- */
        ~VulkanRenderPass() override;

    private:
        friend class VulkanDevice;

        /* --- CONSTRUCTORS --- */
        VulkanRenderPass() = default;

        /* --- PROPERTIES --- */
        const VulkanDevice* device = nullptr;
        VkRenderPass renderPass = VK_NULL_HANDLE;

        u32 colorAttachmentCount = 0;
        bool hasDepthAttachment = false;
        bool writesToDepthAttachment = false;

        struct Attachment
        {
            ImageSampling sampling = ImageSampling::x1;
            bool resolved = false;
        };
        std::vector<Attachment> attachments = { };

        struct Subpass
        {
            std::vector<ImageFormat> colorAttachmentFormats = { };
            bool hasDepthAttachment = false;
            bool writesDepthAttachment = false;

            std::vector<u32> inputs = { };
            std::vector<VkImageLayout> inputLayouts = { };
            VkDescriptorSetLayout inputDescriptorSetLayout = VK_NULL_HANDLE;
        };
        std::vector<Subpass> subpasses = { };

    };

}
