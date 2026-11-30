//
// Created by Nikolay Kanchevski on 9.03.24.
//

#pragma once

#include "../Buffer.h"
#include "../Image.h"
#include "../Sampler.h"
#include "VulkanDeviceFunctionTable.h"
#include "../../Core/HandleManager.hpp"

namespace Sierra
{

    class VulkanDevice;

    class SIERRA_API VulkanResourceTable final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit VulkanResourceTable(const VulkanDevice& device);

        /* --- POLLING METHODS --- */
        [[nodiscard]] UniformBufferID AddUniformBuffer(VkBuffer buffer, uint64 memorySize);
        [[nodiscard]] StorageBufferID AddStorageBuffer(VkBuffer buffer, uint64 memorySize);
        [[nodiscard]] SampledImageID AddSampledImage(VkImageView imageView);
        [[nodiscard]] StorageImageID AddStorageImage(VkImageView imageView);
        [[nodiscard]] SamplerID AddSampler(VkSampler sampler);

        void RemoveUniformBuffer(UniformBufferID ID) noexcept;
        void RemoveStorageBuffer(StorageBufferID ID) noexcept;
        void RemoveSampledImage(SampledImageID ID) noexcept;
        void RemoveStorageImage(StorageImageID ID) noexcept;
        void RemoveSampler(SamplerID ID) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] VkDescriptorPool GetDescriptorPool() const noexcept { return descriptorPool; }
        [[nodiscard]] VkDescriptorSetLayout GetDescriptorSetLayout() const noexcept { return descriptorSetLayout; }
        [[nodiscard]] VkDescriptorSet GetDescriptorSet() const noexcept { return descriptorSet; }

        /* --- CONSTANTS --- */
        constexpr static uint32 BINDLESS_UNIFORM_BUFFER_BINDING         = 0;
        constexpr static uint32 BINDLESS_STORAGE_BUFFER_BINDING         = 1;
        constexpr static uint32 BINDLESS_SAMPLED_IMAGE_BINDING          = 2;
        constexpr static uint32 BINDLESS_STORAGE_IMAGE_BINDING          = 3;
        constexpr static uint32 BINDLESS_SAMPLER_BINDING                = 4;

        constexpr static uint32 BINDLESS_SET                            = 0;
        constexpr static uint32 INPUT_ATTACHMENT_SET                    = 1;

        constexpr static uint32 MAX_UNIFORM_BUFFERS_PER_RESOURCE_TABLE  = 8192;
        constexpr static uint32 MAX_STORAGE_BUFFERS_PER_RESOURCE_TABLE  = 8192;
        constexpr static uint32 MAX_SAMPLED_IMAGES_PER_RESOURCE_TABLE   = 8192;
        constexpr static uint32 MAX_STORAGE_IMAGES_PER_RESOURCE_TABLE   = 8192;
        constexpr static uint32 MAX_SAMPLERS_PER_RESOURCE_TABLE         = 8192;

        /* --- COPY SEMANTICS --- */
        VulkanResourceTable(const VulkanResourceTable&) = delete;
        VulkanResourceTable& operator=(const VulkanResourceTable&) = delete;

        /* --- MOVE SEMANTICS --- */
        VulkanResourceTable(VulkanResourceTable&&) = delete;
        VulkanResourceTable& operator=(VulkanResourceTable&&) = delete;

        /* --- DESTRUCTOR --- */
        ~VulkanResourceTable() noexcept;

    private:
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

        template<ResourceIDType ID>
        [[nodiscard]] ID Add(HandleManager<ID>& IDs, uint32 capacity, uint32 binding, VkDescriptorType descriptorType, const VkDescriptorImageInfo* imageInfo, const VkDescriptorBufferInfo* bufferInfo);

        template<ResourceIDType ID>
        void Remove(HandleManager<ID>& IDs, ID resourceID) noexcept;

    };

}
