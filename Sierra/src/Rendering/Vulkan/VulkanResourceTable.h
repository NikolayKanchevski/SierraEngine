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

    // Bindless descriptor set of a device, which resources accessible from shaders write themselves to once created, and remove themselves from once destroyed (see ResourceID.h)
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
        [[nodiscard]] VkDescriptorSet GetDescriptorSet() const noexcept { return descriptorSet; }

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

        VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
        VkDescriptorSet descriptorSet = VK_NULL_HANDLE;

        uint64 maxUniformBufferRange = 0;
        uint64 maxStorageBufferRange = 0;

        uint32 uniformBufferCapacity = 0;
        uint32 storageBufferCapacity = 0;
        uint32 sampledImageCapacity = 0;
        uint32 storageImageCapacity = 0;
        uint32 samplerCapacity = 0;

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
