//
// Created by Nikolay Kanchevski on 09.03.24.
//

#pragma once

#include "../DeviceResourceID.h"
#include "../../../include/Sierra/Sierra.slang"

#include "VulkanDeviceFunctionTable.h"
#include "../../Core/HandleManager.hpp"

namespace Sierra
{

    class VulkanDevice;

    class SIERRA_API VulkanResourceTable final
    {
    public:
        /* --- POLLING METHODS --- */
        [[nodiscard]] UniformBufferID AddUniformBuffer(VkBuffer buffer, u64 memorySize);
        [[nodiscard]] StorageBufferID AddStorageBuffer(VkBuffer buffer, u64 memorySize);
        [[nodiscard]] SampledImageID AddSampledImage(VkImageView imageView);
        [[nodiscard]] StorageImageID AddStorageImage(VkImageView imageView);
        [[nodiscard]] SamplerID AddSampler(VkSampler sampler);

        void RemoveUniformBuffer(UniformBufferID ID);
        void RemoveStorageBuffer(StorageBufferID ID);
        void RemoveSampledImage(SampledImageID ID);
        void RemoveStorageImage(StorageImageID ID);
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
        HandleManager<UniformBufferID> uniformBuffers = { };
        HandleManager<StorageBufferID> storageBuffers = { };
        HandleManager<SampledImageID> sampledImages = { };
        HandleManager<StorageImageID> storageImages = { };
        HandleManager<SamplerID> samplers = { };

        template<HandleType ID>
        [[nodiscard]] ID Add(HandleManager<ID>& IDs, u32 capacity, u32 binding, VkDescriptorType descriptorType, const VkDescriptorImageInfo* imageInfo, const VkDescriptorBufferInfo* bufferInfo);

        template<HandleType ID>
        void Remove(HandleManager<ID>& IDs, ID resourceID);

    };

}
