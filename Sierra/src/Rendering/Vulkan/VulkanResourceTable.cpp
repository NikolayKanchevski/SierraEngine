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
        const DeviceLimits limits = device->GetLimits();

        // Create descriptor pool
        {
            const std::array poolSizes
            {
                VkDescriptorPoolSize { .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .descriptorCount = limits.uniformBufferCapacity },
                VkDescriptorPoolSize { .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .descriptorCount = limits.storageBufferCapacity },
                VkDescriptorPoolSize { .type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, .descriptorCount = limits.sampledImageCapacity },
                VkDescriptorPoolSize { .type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .descriptorCount = limits.storageImageCapacity },
                VkDescriptorPoolSize { .type = VK_DESCRIPTOR_TYPE_SAMPLER, .descriptorCount = limits.samplerCapacity }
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
            const VkResult result = device->GetFunctionTable().vkCreateDescriptorPool(device->GetVulkanDevice(), &descriptorPoolCreateInfo, nullptr, &descriptorPool);
//            if (result != VK_SUCCESS) HandleVulkanError(result, SR_FORMAT("Could not create resource table of device [{0}], as creation of descriptor pool failed", device->GetName()));
            device->SetResourceName(descriptorPool, VK_OBJECT_TYPE_DESCRIPTOR_POOL, SR_FORMAT("Descriptor Pool of Device [{0}]", device->GetName()));
        }

        // Create descriptor set layout
        {
            const std::array descriptorSetBindings
            {
                VkDescriptorSetLayoutBinding {
                    .binding = BINDLESS_UNIFORM_BUFFER_BINDING,
                    .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                    .descriptorCount = limits.uniformBufferCapacity,
                    .stageFlags = VK_SHADER_STAGE_ALL,
                    .pImmutableSamplers = nullptr
                },
                VkDescriptorSetLayoutBinding {
                    .binding = BINDLESS_STORAGE_BUFFER_BINDING,
                    .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                    .descriptorCount = limits.storageBufferCapacity,
                    .stageFlags = VK_SHADER_STAGE_ALL,
                    .pImmutableSamplers = nullptr
                },
                VkDescriptorSetLayoutBinding {
                    .binding = BINDLESS_SAMPLED_IMAGE_BINDING,
                    .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
                    .descriptorCount = limits.sampledImageCapacity,
                    .stageFlags = VK_SHADER_STAGE_ALL,
                    .pImmutableSamplers = nullptr
                },
                VkDescriptorSetLayoutBinding {
                    .binding = BINDLESS_STORAGE_IMAGE_BINDING,
                    .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
                    .descriptorCount = limits.storageImageCapacity,
                    .stageFlags = VK_SHADER_STAGE_ALL,
                    .pImmutableSamplers = nullptr,
                },
                VkDescriptorSetLayoutBinding {
                    .binding = BINDLESS_SAMPLER_BINDING,
                    .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER,
                    .descriptorCount = limits.samplerCapacity,
                    .stageFlags = VK_SHADER_STAGE_ALL,
                    .pImmutableSamplers = nullptr
                }
            };

            // Set up flags (resources write themselves to the set once created, which happens while it is bound to command buffers being recorded, or executed, so bindings are updatable while
            // bound, and while their unused slots are pending, and slots of resources never used, or already destroyed, need not hold valid descriptors)
            constexpr VkDescriptorBindingFlagsEXT BINDING_FLAGS = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT_EXT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT_EXT | VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT_EXT;

            // NOTE: Some devices (such as NVIDIA's) cannot update uniform buffers after binding, so their binding is only kept updatable while unused slots are pending
            VkPhysicalDeviceDescriptorIndexingFeaturesEXT descriptorIndexingFeatures = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES_EXT };
            device->GetPhysicalDeviceFeatures2(&descriptorIndexingFeatures);

            const std::array<VkDescriptorBindingFlagsEXT, descriptorSetBindings.size()> bindingFlags
            {
                descriptorIndexingFeatures.descriptorBindingUniformBufferUpdateAfterBind ? BINDING_FLAGS : (BINDING_FLAGS & ~VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT_EXT),
                BINDING_FLAGS,
                BINDING_FLAGS,
                BINDING_FLAGS,
                BINDING_FLAGS
            };

            // Set up flags create info
            const VkDescriptorSetLayoutBindingFlagsCreateInfoEXT bindingFlagsCreateInfo
            {
                .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO_EXT,
                .bindingCount = bindingFlags.size(),
                .pBindingFlags = bindingFlags.data()
            };

            // Set up layout create info
            const VkDescriptorSetLayoutCreateInfo descriptorSetLayoutCreateInfo
            {
                .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
                .pNext = &bindingFlagsCreateInfo,
                .flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT,
                .bindingCount = descriptorSetBindings.size(),
                .pBindings = descriptorSetBindings.data()
            };

            // Create bindless descriptor set layout
            const VkResult result = device->GetFunctionTable().vkCreateDescriptorSetLayout(device->GetVulkanDevice(), &descriptorSetLayoutCreateInfo, nullptr, &descriptorSetLayout);
//            if (result != VK_SUCCESS) HandleVulkanError(result, SR_FORMAT("Cannot create Vulkan device [{0}], as creation of descriptor set layout failed", createInfo.name));
            device->SetResourceName(descriptorSetLayout, VK_OBJECT_TYPE_DESCRIPTOR_SET_LAYOUT, SR_FORMAT("Bindless Descriptor Set Layout of Device [{0}]", device->GetName()));
        }

        {
            const VkDescriptorSetAllocateInfo descriptorSetAllocateInfo
            {
                .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
                .descriptorPool = descriptorPool,
                .descriptorSetCount = 1,
                .pSetLayouts = &descriptorSetLayout
            };

            const VkResult result = device->GetFunctionTable().vkAllocateDescriptorSets(device->GetVulkanDevice(), &descriptorSetAllocateInfo, &descriptorSet);
//            if (result != VK_SUCCESS) HandleVulkanError(result, SR_FORMAT("Could not create resource table of device [{0}], as allocation of descriptor set failed", device->GetName()));
            device->SetResourceName(descriptorSet, VK_OBJECT_TYPE_DESCRIPTOR_SET, SR_FORMAT("Bindless Descriptor Set of Device [{0}]", device->GetName()));
        }
    }

    /* --- POLLING METHODS --- */

    UniformBufferID VulkanResourceTable::AddUniformBuffer(const VkBuffer buffer, const uint64 memorySize)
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

    StorageBufferID VulkanResourceTable::AddStorageBuffer(const VkBuffer buffer, const uint64 memorySize)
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
        device->GetFunctionTable().vkDestroyDescriptorSetLayout(device->GetVulkanDevice(), descriptorSetLayout, nullptr);
        device->GetFunctionTable().vkDestroyDescriptorPool(device->GetVulkanDevice(), descriptorPool, nullptr);
    }

}
