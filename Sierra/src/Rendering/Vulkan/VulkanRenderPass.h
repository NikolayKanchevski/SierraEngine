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
    [[nodiscard]] SIERRA_API VkAttachmentLoadOp AttachmentLoadOperationToVkAttachmentLoadOp(RenderPassAttachmentLoadOperation loadOperation) noexcept;
    [[nodiscard]] SIERRA_API VkAttachmentStoreOp AttachmentStoreOperationToVkAttachmentStoreOp(RenderPassAttachmentStoreOperation storeOperation) noexcept;

    class SIERRA_API VulkanRenderPass final : public RenderPass, public VulkanResource
    {
    public:
        /* --- CONSTRUCTORS --- */
        VulkanRenderPass(const VulkanDevice& device, const RenderPassCreateInfo& createInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] u32 GetSubpassCount() const noexcept override { return static_cast<u32>(subpasses.size()); }

        [[nodiscard]] u32 GetColorAttachmentCount() const noexcept override { return colorAttachmentCount; }
        [[nodiscard]] bool HasDepthAttachment() const noexcept override { return hasDepthAttachment; }

        [[nodiscard]] VkRenderPass GetVulkanRenderPass() const noexcept { return renderPass; }
        [[nodiscard]] bool WritesToDepthAttachment() const noexcept { return writesToDepthAttachment; }

        [[nodiscard]] u32 GetSpecifiedAttachmentCount() const noexcept { return static_cast<u32>(attachments.size()); }
        [[nodiscard]] ImageSampling GetAttachmentSampling(const u32 attachmentIndex) const noexcept { return attachments[attachmentIndex].sampling; }
        [[nodiscard]] bool IsAttachmentResolved(const u32 attachmentIndex) const noexcept { return attachments[attachmentIndex].resolved; } // Multisampled color attachments, which get rendered to, are resolved into the resolve images framebuffers specify for them

        [[nodiscard]] u32 GetSubpassColorAttachmentCount(const u32 subpassIndex) const noexcept { return subpasses[subpassIndex].colorAttachmentCount; }
        [[nodiscard]] bool SubpassHasDepthAttachment(const u32 subpassIndex) const noexcept { return subpasses[subpassIndex].hasDepthAttachment; }
        [[nodiscard]] bool SubpassWritesDepthAttachment(const u32 subpassIndex) const noexcept { return subpasses[subpassIndex].writesDepthAttachment; }
        [[nodiscard]] std::span<const u32> GetSubpassInputs(const u32 subpassIndex) const noexcept { return subpasses[subpassIndex].inputs; }
        [[nodiscard]] std::span<const VkImageLayout> GetSubpassInputLayouts(const u32 subpassIndex) const noexcept { return subpasses[subpassIndex].inputLayouts; }
        [[nodiscard]] VkDescriptorSetLayout GetSubpassInputDescriptorSetLayout(const u32 subpassIndex) const noexcept { return subpasses[subpassIndex].inputDescriptorSetLayout; } // Null for subpasses without inputs

        /* --- COPY SEMANTICS --- */
        VulkanRenderPass(const VulkanRenderPass&) = delete;
        VulkanRenderPass& operator=(const VulkanRenderPass&) = delete;

        /* --- MOVE SEMANTICS --- */
        VulkanRenderPass(VulkanRenderPass&&) noexcept = default;
        VulkanRenderPass& operator=(VulkanRenderPass&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~VulkanRenderPass() noexcept override;

    private:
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
            u32 colorAttachmentCount = 0;
            bool hasDepthAttachment = false;
            bool writesDepthAttachment = false;

            std::vector<u32> inputs = { };
            std::vector<VkImageLayout> inputLayouts = { };
            VkDescriptorSetLayout inputDescriptorSetLayout = VK_NULL_HANDLE;
        };
        std::vector<Subpass> subpasses = { };

    };

}
