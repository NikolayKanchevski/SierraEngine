//
// Created by Nikolay Kanchevski on 09.03.24.
//

#include "VulkanResourceTable.h"

#include "VulkanDevice.h"
#include "VulkanErrors.h"

namespace Sierra
{

    /* --- POLLING METHODS --- */

    UniformBufferID VulkanResourceTable::AddUniformBuffer(const VkBuffer buffer, const u64 memorySize)
    {
        // NOTE: Shaders can only see as much of a uniform buffer as the device allows to be bound at once
        const VkDescriptorBufferInfo bufferInfo
        {
            .buffer = buffer,
            .offset = 0,
            .range = memorySize
        };

        return Add(uniformBuffers, device->GetLimits().uniformBufferCapacity, BINDLESS_UNIFORM_BUFFER_BINDING, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, nullptr, &bufferInfo);
    }

    StorageBufferID VulkanResourceTable::AddStorageBuffer(const VkBuffer buffer, const u64 memorySize)
    {
        const VkDescriptorBufferInfo bufferInfo
        {
            .buffer = buffer,
            .offset = 0,
            .range = memorySize
        };

        return Add(storageBuffers, device->GetLimits().storageBufferCapacity, BINDLESS_STORAGE_BUFFER_BINDING, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &bufferInfo);
    }

    SampledImageID VulkanResourceTable::AddSampledImage(const VkImageView imageView)
    {
        const VkDescriptorImageInfo imageInfo
        {
            .sampler = VK_NULL_HANDLE,
            .imageView = imageView,
            .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
        };

        return Add(sampledImages, device->GetLimits().sampledImageCapacity, BINDLESS_SAMPLED_IMAGE_BINDING, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, &imageInfo, nullptr);
    }

    StorageImageID VulkanResourceTable::AddStorageImage(const VkImageView imageView)
    {
        const VkDescriptorImageInfo imageInfo
        {
            .sampler = VK_NULL_HANDLE,
            .imageView = imageView,
            .imageLayout = VK_IMAGE_LAYOUT_GENERAL
        };

        return Add(storageImages, device->GetLimits().storageImageCapacity, BINDLESS_STORAGE_IMAGE_BINDING, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, &imageInfo, nullptr);
    }

    SamplerID VulkanResourceTable::AddSampler(const VkSampler sampler)
    {
        const VkDescriptorImageInfo imageInfo
        {
            .sampler = sampler,
            .imageView = VK_NULL_HANDLE,
            .imageLayout = VK_IMAGE_LAYOUT_UNDEFINED
        };

        return Add(samplers, device->GetLimits().samplerCapacity, BINDLESS_SAMPLER_BINDING, VK_DESCRIPTOR_TYPE_SAMPLER, &imageInfo, nullptr);
    }

    void VulkanResourceTable::RemoveUniformBuffer(const UniformBufferID ID)
    {
        Remove(uniformBuffers, ID);
    }

    void VulkanResourceTable::RemoveStorageBuffer(const StorageBufferID ID)
    {
        Remove(storageBuffers, ID);
    }

    void VulkanResourceTable::RemoveSampledImage(const SampledImageID ID)
    {
        Remove(sampledImages, ID);
    }

    void VulkanResourceTable::RemoveStorageImage(const StorageImageID ID)
    {
        Remove(storageImages, ID);
    }

    void VulkanResourceTable::RemoveSampler(const SamplerID ID)
    {
        Remove(samplers, ID);
    }

    /* --- PRIVATE METHODS --- */

    template<HandleType ID>
    ID VulkanResourceTable::Add(HandleManager<ID>& IDs, const u32 capacity, const u32 binding, const VkDescriptorType descriptorType, const VkDescriptorImageInfo* const imageInfo, const VkDescriptorBufferInfo* const bufferInfo)
    {
        const std::lock_guard lock(mutex);

        const ID resourceID = IDs.AddItem();
        if (resourceID.GetValue() >= capacity)
        {
            IDs.RemoveItem(resourceID);
            SR_THROW_IF(true, InvalidOperationError(SR_FORMAT("Cannot add resource to binding [{0}] of resource table of device [{1}], as all [{2}] of its slots are taken", binding, device->GetName(), capacity)));
            return { };
        }

        // NOTE: The slot is free, so no command buffer can be using it, and bindings are created with VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT and VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT,
        // so it can be written while the set is bound to command buffers being recorded, or executed
        const VkWriteDescriptorSet writeDescriptorSet
        {
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = descriptorSet,
            .dstBinding = binding,
            .dstArrayElement = resourceID.GetValue(),
            .descriptorCount = 1,
            .descriptorType = descriptorType,
            .pImageInfo = imageInfo,
            .pBufferInfo = bufferInfo
        };

        device->GetFunctionTable().vkUpdateDescriptorSets(device->GetVulkanDevice(), 1, &writeDescriptorSet, 0, nullptr);
        return resourceID;
    }

    template<HandleType ID>
    void VulkanResourceTable::Remove(HandleManager<ID>& IDs, const ID resourceID)
    {
        // NOTE: Resources are only destroyed once the GPU is done with them, so nothing can be reading the slot anymore, and its (now dangling) descriptor is left as is, which partially bound bindings allow
        const std::lock_guard lock(mutex);
        IDs.RemoveItem(resourceID);
    }

}
