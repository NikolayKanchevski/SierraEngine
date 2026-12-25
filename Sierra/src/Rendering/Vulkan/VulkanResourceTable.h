//
// Created by Nikolay Kanchevski on 09.03.24.
//

#pragma once

#include "../DeviceResourceID.h"
#include "VulkanDeviceFunctionTable.h"
#include "../../Core/HandleManager.hpp"
#include "../../../include/Sierra/Sierra.slang"

namespace Sierra
{

    class VulkanDevice;

    class SIERRA_API VulkanResourceTable final
    {
    public:
        /* --- POLLING METHODS --- */
        // NOTE: A buffer or image takes a single slot, at which each of its given views (VK_NULL_HANDLE for ones shaders cannot access it as) is written to its binding, so whichever way shaders access it, its ID is the same
        [[nodiscard]] BufferID AddBuffer(VkBuffer uniformBuffer, VkBuffer storageBuffer, u64 memorySize);
        [[nodiscard]] ImageID AddImage(VkImageView sampledImageView, VkImageView storageImageView);
        [[nodiscard]] SamplerID AddSampler(VkSampler sampler);

        void RemoveBuffer(BufferID ID);
        void RemoveImage(ImageID ID);
        void RemoveSampler(SamplerID ID);

        /* --- GETTER METHODS --- */
        [[nodiscard]] VkDescriptorPool GetDescriptorPool() const { return descriptorPool; }
        [[nodiscard]] VkDescriptorSetLayout GetDescriptorSetLayout() const { return descriptorSetLayout; }
        [[nodiscard]] VkDescriptorSet GetDescriptorSet() const { return descriptorSet; }

        /* --- CONSTANTS --- */
        constexpr static u32 MAX_UNIFORM_BUFFERS_PER_RESOURCE_TABLE  = 8192;
        constexpr static u32 MAX_STORAGE_BUFFERS_PER_RESOURCE_TABLE  = 8192;
        constexpr static u32 MAX_SAMPLED_IMAGES_PER_RESOURCE_TABLE   = 8192;
        constexpr static u32 MAX_STORAGE_IMAGES_PER_RESOURCE_TABLE   = 8192;
        constexpr static u32 MAX_SAMPLERS_PER_RESOURCE_TABLE         = 8192;

    private:
        friend class VulkanDevice;
        friend class VulkanInstance;

        /* --- CONSTRUCTORS --- */
        VulkanResourceTable() = default;

        const VulkanDevice* device = nullptr;

        VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
        VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
        VkDescriptorSet descriptorSet = VK_NULL_HANDLE;

        std::mutex mutex = { };
        HandleManager<BufferID> buffers = { };
        HandleManager<ImageID> images = { };
        HandleManager<SamplerID> samplers = { };

        struct Descriptor
        {
            u32 binding = 0;
            u32 capacity = 0;
            VkDescriptorType descriptorType = VK_DESCRIPTOR_TYPE_MAX_ENUM;
            VkDescriptorImageInfo imageInfo = { };
            VkDescriptorBufferInfo bufferInfo = { };
        };

        template<HandleType ID>
        [[nodiscard]] ID Add(HandleManager<ID>& IDs, std::span<const Descriptor> descriptors);

        template<HandleType ID>
        void Remove(HandleManager<ID>& IDs, ID resourceID);

    };

}
