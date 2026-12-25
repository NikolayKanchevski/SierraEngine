//
// Created by Nikolay Kanchevski on 09.03.24.
//

#include "VulkanResourceTable.h"

#include "VulkanDevice.h"
#include "VulkanErrors.h"

namespace Sierra
{

    /* --- POLLING METHODS --- */

    BufferID VulkanResourceTable::AddBuffer(const VkBuffer uniformBuffer, const VkBuffer storageBuffer, const u64 memorySize)
    {
        std::array<Descriptor, 2> descriptors = { };
        u32 descriptorCount = 0;

        // NOTE: Shaders can only see as much of a uniform buffer as the device allows to be bound at once
        if (uniformBuffer != VK_NULL_HANDLE)
        {
            descriptors[descriptorCount++] = Descriptor
            {
                .binding = BINDLESS_UNIFORM_BUFFER_BINDING,
                .capacity = device->GetLimits().uniformBufferCapacity,
                .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                .bufferInfo = { .buffer = uniformBuffer, .offset = 0, .range = memorySize }
            };
        }

        if (storageBuffer != VK_NULL_HANDLE)
        {
            descriptors[descriptorCount++] = Descriptor
            {
                .binding = BINDLESS_STORAGE_BUFFER_BINDING,
                .capacity = device->GetLimits().storageBufferCapacity,
                .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                .bufferInfo = { .buffer = storageBuffer, .offset = 0, .range = memorySize }
            };
        }

        return Add(buffers, std::span(descriptors.data(), descriptorCount));
    }

    ImageID VulkanResourceTable::AddImage(const VkImageView sampledImageView, const VkImageView storageImageView)
    {
        std::array<Descriptor, 2> descriptors = { };
        u32 descriptorCount = 0;

        if (sampledImageView != VK_NULL_HANDLE)
        {
            descriptors[descriptorCount++] = Descriptor
            {
                .binding = BINDLESS_SAMPLED_IMAGE_BINDING,
                .capacity = device->GetLimits().sampledImageCapacity,
                .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
                .imageInfo = { .sampler = VK_NULL_HANDLE, .imageView = sampledImageView, .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }
            };
        }

        if (storageImageView != VK_NULL_HANDLE)
        {
            descriptors[descriptorCount++] = Descriptor
            {
                .binding = BINDLESS_STORAGE_IMAGE_BINDING,
                .capacity = device->GetLimits().storageImageCapacity,
                .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
                .imageInfo = { .sampler = VK_NULL_HANDLE, .imageView = storageImageView, .imageLayout = VK_IMAGE_LAYOUT_GENERAL }
            };
        }

        return Add(images, std::span(descriptors.data(), descriptorCount));
    }

    SamplerID VulkanResourceTable::AddSampler(const VkSampler sampler)
    {
        const Descriptor descriptor
        {
            .binding = BINDLESS_SAMPLER_BINDING,
            .capacity = device->GetLimits().samplerCapacity,
            .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER,
            .imageInfo = { .sampler = sampler, .imageView = VK_NULL_HANDLE, .imageLayout = VK_IMAGE_LAYOUT_UNDEFINED }
        };

        return Add(samplers, { &descriptor, 1 });
    }

    void VulkanResourceTable::RemoveBuffer(const BufferID ID)
    {
        Remove(buffers, ID);
    }

    void VulkanResourceTable::RemoveImage(const ImageID ID)
    {
        Remove(images, ID);
    }

    void VulkanResourceTable::RemoveSampler(const SamplerID ID)
    {
        Remove(samplers, ID);
    }

    /* --- PRIVATE METHODS --- */

    template<HandleType ID>
    ID VulkanResourceTable::Add(HandleManager<ID>& IDs, const std::span<const Descriptor> descriptors)
    {
        const std::lock_guard lock(mutex);

        const ID resourceID = IDs.AddItem();
        for (const Descriptor& descriptor : descriptors)
        {
            if (std::to_underlying(resourceID) >= descriptor.capacity)
            {
                IDs.RemoveItem(resourceID);
                SR_THROW_IF(true, InvalidOperationError(SR_FORMAT("Cannot add resource to binding [{0}] of resource table of device [{1}], as all [{2}] of its slots are taken", descriptor.binding, device->GetName(), descriptor.capacity)));
                return { };
            }
        }

        // NOTE: The slot is free, so no command buffer can be using it, and bindings are created with VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT and VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT,
        // so it can be written while the set is bound to command buffers being recorded, or executed
        for (const Descriptor& descriptor : descriptors)
        {
            const bool isBuffer = descriptor.descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER || descriptor.descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            const VkWriteDescriptorSet writeDescriptorSet
            {
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .dstSet = descriptorSet,
                .dstBinding = descriptor.binding,
                .dstArrayElement = std::to_underlying(resourceID),
                .descriptorCount = 1,
                .descriptorType = descriptor.descriptorType,
                .pImageInfo = !isBuffer ? &descriptor.imageInfo : nullptr,
                .pBufferInfo = isBuffer ? &descriptor.bufferInfo : nullptr
            };

            device->GetFunctionTable().vkUpdateDescriptorSets(device->GetVulkanDevice(), 1, &writeDescriptorSet, 0, nullptr);
        }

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
