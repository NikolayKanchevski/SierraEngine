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
        [[nodiscard]] std::string_view GetName() const noexcept override { return name; }

        [[nodiscard]] uint32 GetSubpassCount() const noexcept override { return subpassCount; }

        [[nodiscard]] uint32 GetColorAttachmentCount() const noexcept override { return colorAttachmentCount; }
        [[nodiscard]] bool HasDepthAttachment() const noexcept override { return hasDepthAttachment; }

        [[nodiscard]] VkRenderPass GetVulkanRenderPass() const noexcept { return renderPass; }
        [[nodiscard]] bool WritesToDepthAttachment() const noexcept { return writesToDepthAttachment; }

        [[nodiscard]] uint32 GetSubpassColorAttachmentCount(const uint32 subpassIndex) const noexcept { return subpasses[subpassIndex].colorAttachmentCount; }
        [[nodiscard]] bool SubpassHasDepthAttachment(const uint32 subpassIndex) const noexcept { return subpasses[subpassIndex].hasDepthAttachment; }
        [[nodiscard]] std::span<const uint32> GetSubpassInputs(const uint32 subpassIndex) const noexcept { return subpasses[subpassIndex].inputs; }
        [[nodiscard]] VkDescriptorSetLayout GetSubpassInputDescriptorSetLayout(const uint32 subpassIndex) const noexcept { return subpasses[subpassIndex].inputDescriptorSetLayout; } // Null for subpasses without inputs

        /* --- COPY SEMANTICS --- */
        VulkanRenderPass(const VulkanRenderPass&) = delete;
        VulkanRenderPass& operator=(const VulkanRenderPass&) = delete;

        /* --- MOVE SEMANTICS --- */
        VulkanRenderPass(VulkanRenderPass&&) noexcept = default;
        VulkanRenderPass& operator=(VulkanRenderPass&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~VulkanRenderPass() noexcept override;

    private:
        std::string name = { };
        const VulkanDevice* device = nullptr;

        uint32 subpassCount = 0;
        VkRenderPass renderPass = VK_NULL_HANDLE;

        uint32 colorAttachmentCount = 0;
        bool hasDepthAttachment = false;
        bool writesToDepthAttachment = false;

        struct Subpass
        {
            uint32 colorAttachmentCount = 0;
            bool hasDepthAttachment = false;

            std::vector<uint32> inputs = { };
            VkDescriptorSetLayout inputDescriptorSetLayout = VK_NULL_HANDLE;
        };
        std::vector<Subpass> subpasses = { };

    };

}
