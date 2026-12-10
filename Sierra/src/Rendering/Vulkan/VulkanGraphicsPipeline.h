//
// Created by Nikolay Kanchevski on 28.12.23.
//

#pragma once

#include "../GraphicsPipeline.h"
#include "VulkanResource.h"

#include "VulkanDevice.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API VkCullModeFlags CullModeToVkCullMode(CullMode cullMode);
    [[nodiscard]] SIERRA_API VkPolygonMode ShadeModeToVkPolygonMode(ShadeMode shadeMode);
    [[nodiscard]] SIERRA_API VkFrontFace FrontFaceModeToVkFrontFace(FrontFaceMode frontFaceMode);

    class SIERRA_API VulkanGraphicsPipeline final : public GraphicsPipeline, public VulkanResource
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] VkPipeline GetVulkanPipeline() const { return pipeline; }
        [[nodiscard]] VkPipelineLayout GetVulkanPipelineLayout() const { return inputPipelineLayout != VK_NULL_HANDLE ? inputPipelineLayout : device->GetPipelineLayout(pushConstantMemorySize); }
        [[nodiscard]] bool ReadsSubpassInputs() const { return inputPipelineLayout != VK_NULL_HANDLE; }
        [[nodiscard]] size GetVertexStride() const { return vertexStride; }

        /* --- DESTRUCTOR --- */
        ~VulkanGraphicsPipeline() override;

    private:
        friend class VulkanDevice;

        /* --- CONSTRUCTORS --- */
        VulkanGraphicsPipeline() = default;

        /* --- PROPERTIES --- */
        const VulkanDevice* device = nullptr;

        VkPipeline pipeline = VK_NULL_HANDLE;
        VkPipelineLayout inputPipelineLayout = VK_NULL_HANDLE; // Only created if its subpass has inputs
        size vertexStride = 0;
        u16 pushConstantMemorySize = 0;

    };

}
