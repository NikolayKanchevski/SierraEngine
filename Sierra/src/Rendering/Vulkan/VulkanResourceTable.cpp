//
// Created by Nikolay Kanchevski on 9.03.24.
//

#include "VulkanResourceTable.h"

#include "VulkanDevice.h"
#include "VulkanErrorHandler.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    VulkanResourceTable::VulkanResourceTable(const VulkanDevice& givenDevice)
        : device(&givenDevice)
    {
        SR_THROW_IF(!device->IsExtensionLoaded(VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME), UnsupportedFeatureError(SR_FORMAT("Cannot create resource table of device [{0}], as it does not support descriptor indexing", device->GetName())));

        const VkPhysicalDeviceProperties2 physicalDeviceProperties = device->GetPhysicalDeviceProperties2();
        maxUniformBufferRange = physicalDeviceProperties.properties.limits.maxUniformBufferRange;
        maxStorageBufferRange = physicalDeviceProperties.properties.limits.maxStorageBufferRange;

        // NOTE: Must match the descriptor counts of the descriptor set layout of the device
        const DeviceLimits limits = device->GetLimits();
        uniformBufferCapacity = limits.resourceTableUniformBufferCapacity;
        storageBufferCapacity = limits.resourceTableStorageBufferCapacity;
        sampledImageCapacity = limits.resourceTableSampledImageCapacity;
        storageImageCapacity = limits.resourceTableStorageImageCapacity;
        samplerCapacity = limits.resourceTableSamplerCapacity;

        // Set up pool sizes
        const std::array poolSizes
        {
            VkDescriptorPoolSize {
                .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                .descriptorCount = uniformBufferCapacity
            },
            VkDescriptorPoolSize {
                .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                .descriptorCount = storageBufferCapacity
            },
            VkDescriptorPoolSize {
                .type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
                .descriptorCount = sampledImageCapacity
            },
            VkDescriptorPoolSize {
                .type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
                .descriptorCount = storageImageCapacity
            },
            VkDescriptorPoolSize {
                .type = VK_DESCRIPTOR_TYPE_SAMPLER,
                .descriptorCount = samplerCapacity
            }
        };

        // Set up pool create info (descriptors are written whenever resources are created, which happens while command buffers using the set are being recorded, or are executing)
        const VkDescriptorPoolCreateInfo descriptorPoolCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
            .flags = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT,
            .maxSets = 1,
            .poolSizeCount = poolSizes.size(),
            .pPoolSizes = poolSizes.data()
        };

        // Create descriptor pool
        VkResult result = device->GetFunctionTable().vkCreateDescriptorPool(device->GetVulkanDevice(), &descriptorPoolCreateInfo, nullptr, &descriptorPool);
        if (result != VK_SUCCESS) HandleVulkanError(result, SR_FORMAT("Could not create resource table of device [{0}], as creation of descriptor pool failed", device->GetName()));
        device->SetResourceName(descriptorPool, VK_OBJECT_TYPE_DESCRIPTOR_POOL, SR_FORMAT("Descriptor pool of resource table of device [{0}]", device->GetName()));

        // Set up set allocate info
        VkDescriptorSetLayout descriptorSetLayout = device->GetDescriptorSetLayout();
        const VkDescriptorSetAllocateInfo descriptorSetAllocateInfo
        {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
            .descriptorPool = descriptorPool,
            .descriptorSetCount = 1,
            .pSetLayouts = &descriptorSetLayout
        };

        // Allocate descriptor set
        result = device->GetFunctionTable().vkAllocateDescriptorSets(device->GetVulkanDevice(), &descriptorSetAllocateInfo, &descriptorSet);
        if (result != VK_SUCCESS) HandleVulkanError(result, SR_FORMAT("Could not create resource table of device [{0}], as allocation of descriptor set failed", device->GetName()));
        device->SetResourceName(descriptorSet, VK_OBJECT_TYPE_DESCRIPTOR_SET, SR_FORMAT("Descriptor set of resource table of device [{0}]", device->GetName()));
    }

    /* --- POLLING METHODS --- */

    UniformBufferID VulkanResourceTable::AddUniformBuffer(const VkBuffer buffer, const uint64 memorySize)
    {
        // NOTE: Shaders can only see as much of a uniform buffer as the device allows to be bound at once
        const VkDescriptorBufferInfo bufferInfo
        {
            .buffer = buffer,
            .offset = 0,
            .range = glm::min(memorySize, maxUniformBufferRange)
        };

        return Add(uniformBuffers, uniformBufferCapacity, VulkanDevice::BINDLESS_UNIFORM_BUFFER_BINDING, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, nullptr, &bufferInfo);
    }

    StorageBufferID VulkanResourceTable::AddStorageBuffer(const VkBuffer buffer, const uint64 memorySize)
    {
        const VkDescriptorBufferInfo bufferInfo
        {
            .buffer = buffer,
            .offset = 0,
            .range = glm::min(memorySize, maxStorageBufferRange)
        };

        return Add(storageBuffers, storageBufferCapacity, VulkanDevice::BINDLESS_STORAGE_BUFFER_BINDING, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &bufferInfo);
    }

    SampledImageID VulkanResourceTable::AddSampledImage(const VkImageView imageView)
    {
        const VkDescriptorImageInfo imageInfo
        {
            .sampler = VK_NULL_HANDLE,
            .imageView = imageView,
            .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
        };

        return Add(sampledImages, sampledImageCapacity, VulkanDevice::BINDLESS_SAMPLED_IMAGE_BINDING, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, &imageInfo, nullptr);
    }

    StorageImageID VulkanResourceTable::AddStorageImage(const VkImageView imageView)
    {
        const VkDescriptorImageInfo imageInfo
        {
            .sampler = VK_NULL_HANDLE,
            .imageView = imageView,
            .imageLayout = VK_IMAGE_LAYOUT_GENERAL
        };

        return Add(storageImages, storageImageCapacity, VulkanDevice::BINDLESS_STORAGE_IMAGE_BINDING, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, &imageInfo, nullptr);
    }

    SamplerID VulkanResourceTable::AddSampler(const VkSampler sampler)
    {
        const VkDescriptorImageInfo imageInfo
        {
            .sampler = sampler,
            .imageView = VK_NULL_HANDLE,
            .imageLayout = VK_IMAGE_LAYOUT_UNDEFINED
        };

        return Add(samplers, samplerCapacity, VulkanDevice::BINDLESS_SAMPLER_BINDING, VK_DESCRIPTOR_TYPE_SAMPLER, &imageInfo, nullptr);
    }

    void VulkanResourceTable::RemoveUniformBuffer(const UniformBufferID ID) noexcept
    {
        Remove(uniformBuffers, ID);
    }

    void VulkanResourceTable::RemoveStorageBuffer(const StorageBufferID ID) noexcept
    {
        Remove(storageBuffers, ID);
    }

    void VulkanResourceTable::RemoveSampledImage(const SampledImageID ID) noexcept
    {
        Remove(sampledImages, ID);
    }

    void VulkanResourceTable::RemoveStorageImage(const StorageImageID ID) noexcept
    {
        Remove(storageImages, ID);
    }

    void VulkanResourceTable::RemoveSampler(const SamplerID ID) noexcept
    {
        Remove(samplers, ID);
    }

    /* --- PRIVATE METHODS --- */

    template<ResourceIDType ID>
    ID VulkanResourceTable::Add(HandleManager<ID>& IDs, const uint32 capacity, const uint32 binding, const VkDescriptorType descriptorType, const VkDescriptorImageInfo* const imageInfo, const VkDescriptorBufferInfo* const bufferInfo)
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

    template<ResourceIDType ID>
    void VulkanResourceTable::Remove(HandleManager<ID>& IDs, const ID resourceID) noexcept
    {
        if (!resourceID.HasValue()) return;

        // NOTE: Resources are only destroyed once the GPU is done with them, so nothing can be reading the slot anymore, and its (now dangling) descriptor is left as is, which partially bound bindings allow
        const std::lock_guard lock(mutex);
        IDs.RemoveItem(resourceID);
    }

    /* --- DESTRUCTOR --- */

    VulkanResourceTable::~VulkanResourceTable() noexcept
    {
        device->GetFunctionTable().vkDestroyDescriptorPool(device->GetVulkanDevice(), descriptorPool, nullptr);
    }

}
