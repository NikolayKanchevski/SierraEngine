//
// Created by Nikolay Kanchevski on 10.09.23.
//

#include "VulkanDevice.h"

#include "VulkanImage.h"
#include "VulkanQueue.h"
#include "VulkanBuffer.h"
#include "VulkanSwapchain.h"
#include "VulkanErrors.h"
#include "VulkanResourceTable.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    DeviceResult VkResultToDeviceResult(const VkResult result)
    {
        switch (result)
        {
            case VK_SUCCESS:                        return DeviceResult::Success;
            case VK_ERROR_OUT_OF_HOST_MEMORY:       return DeviceResult::InsufficientRAM;
            case VK_ERROR_OUT_OF_DEVICE_MEMORY:     return DeviceResult::InsufficientVRAM;
            case VK_ERROR_FEATURE_NOT_PRESENT:      return DeviceResult::UnsupportedFeature;
            case VK_ERROR_FORMAT_NOT_SUPPORTED:     return DeviceResult::UnsupportedFormat;
            default:                                break;
        }

        return DeviceResult::Unknown;
    }

    namespace
    {
        [[nodiscard]] bool DeviceDescriptionSatisfactory(const VulkanDeviceDescription& description, const DeviceRequirements& requirements)
        {
            if (!description.supportsRequiredFeatures || !description.supportsRequiredExtensions)
                return false;

            if ((description.operations & requirements.operations) != std::to_underlying(requirements.operations))
                return false;

            if ((description.supportedFeatures & requirements.features) != std::to_underlying(requirements.features))
                return false;

            if (
                description.limits.uniformBufferCapacity < requirements.limits.uniformBufferCapacity ||
                description.limits.maxStorageBufferMemorySize < requirements.limits.maxStorageBufferMemorySize ||
                description.limits.storageBufferCapacity < requirements.limits.storageBufferCapacity ||
                description.limits.maxLineImageDimensions < requirements.limits.maxLineImageDimensions ||
                description.limits.maxPlaneImageDimensions < requirements.limits.maxPlaneImageDimensions ||
                description.limits.maxVolumeImageDimensions < requirements.limits.maxVolumeImageDimensions ||
                description.limits.maxCubeImageDimensions < requirements.limits.maxCubeImageDimensions ||
                description.limits.sampledImageCapacity < requirements.limits.sampledImageCapacity ||
                description.limits.storageImageCapacity < requirements.limits.storageImageCapacity ||
                description.limits.samplerCapacity < requirements.limits.samplerCapacity ||
                description.limits.maxFramebufferWidth < requirements.limits.maxFramebufferWidth ||
                description.limits.maxFramebufferHeight < requirements.limits.maxFramebufferHeight ||
                description.limits.maxDrawIndirectCount < requirements.limits.maxDrawIndirectCount ||
                description.limits.maxWorkGroupSize.x < requirements.limits.maxWorkGroupSize.x ||
                description.limits.maxWorkGroupSize.y < requirements.limits.maxWorkGroupSize.y ||
                description.limits.maxWorkGroupSize.z < requirements.limits.maxWorkGroupSize.z ||
                description.limits.maxWorkGroupCount.x < requirements.limits.maxWorkGroupCount.x ||
                description.limits.maxWorkGroupCount.y < requirements.limits.maxWorkGroupCount.y ||
                description.limits.maxWorkGroupCount.z < requirements.limits.maxWorkGroupCount.z ||
                description.limits.highestImageSampling < requirements.limits.highestImageSampling ||
                description.limits.highestSamplerAnisotropy < requirements.limits.highestSamplerAnisotropy
            )
            {
                return false;
            }

            return true;
        }

        [[nodiscard]] u32 GetDeviceDescriptionScore(const VulkanDeviceDescription& description)
        {
            // NOTE: Type outweighs everything else combined (the gap between any two types is larger than the most all other terms can add up to), so a better type always wins, and the rest only rank devices of the same type
            u32 score = 0;
            switch (description.type)
            {
                case DeviceType::Discrete:      score += 40'000; break;
                case DeviceType::Integrated:    score += 30'000; break;
                case DeviceType::Virtual:       score += 20'000; break;
                case DeviceType::CPU:           score += 10'000; break;
                case DeviceType::Unknown:       break;
            }

            // Memory is capped, as integrated GPUs report shared system RAM, and past a point more of it says little about performance
            constexpr u64 GIBIBYTE = 1024ULL * 1024ULL * 1024ULL;
            score += static_cast<u32>(glm::min(description.deviceLocalMemorySize / GIBIBYTE, 32ULL)) * 100;

            // Families with compute or transfer, but no graphics, can run work asynchronously alongside rendering
            for (const VulkanQueueFamilyDescription& queueFamilyDescription : description.queueFamilyDescriptions)
            {
                if (!(queueFamilyDescription.operations & QueueOperations::Graphics) && queueFamilyDescription.operations & (QueueOperations::Compute | QueueOperations::Transfer))
                {
                    score += 250;
                }
            }

            score += static_cast<u32>(std::popcount(std::to_underlying(description.supportedFeatures))) * 200;

            score += glm::min(description.limits.maxPlaneImageDimensions / 1024, 32U) * 10;
            score += static_cast<u32>(std::to_underlying(description.limits.highestImageSampling)) * 20;
            score += static_cast<u32>(std::to_underlying(description.limits.highestSamplerAnisotropy)) * 20;

            return score;
        }

        InstanceResult LoadQueueDescriptions(const VulkanDevice& device, const std::span<const VkDeviceQueueCreateInfo> queueCreateInfos, const u32 queueCount, std::vector<VulkanQueueDescription>& outQueueDescriptions)
        {
            // Set up semaphore type
            constexpr VkSemaphoreTypeCreateInfo semaphoreTypeCreateInfo
            {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO,
                .semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE,
                .initialValue = 0
            };

            // Set up semaphore create info
            const VkSemaphoreCreateInfo semaphoreCreateInfo
            {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
                .pNext = &semaphoreTypeCreateInfo
            };

            u32 queueIndex = 0;
            std::vector<VulkanQueueDescription> queueDescriptions(queueCount);
            for (const VkDeviceQueueCreateInfo& queueCreateInfo : queueCreateInfos)
            {
                for (u32 i = 0; i < queueCreateInfo.queueCount; i++)
                {
                    VulkanQueueDescription& queueDescription = queueDescriptions[queueIndex];
                    queueIndex++;

                    queueDescription.family = queueCreateInfo.queueFamilyIndex;
                    queueDescription.operations = device.GetDescription().queueFamilyDescriptions[queueDescription.family].operations;

                    device.GetFunctionTable().vkGetDeviceQueue(device.GetVulkanDevice(), queueDescription.family, i, &queueDescription.queue);
                    device.SetResourceName(queueDescription.queue, VK_OBJECT_TYPE_QUEUE, SR_FORMAT("Queue [{0}] of family [{1}] of device [{2}]", i, queueDescription.family, device.GetName()));

                    // Create semaphore
                    const VkResult result = device.GetFunctionTable().vkCreateSemaphore(device.GetVulkanDevice(), &semaphoreCreateInfo, nullptr, &queueDescription.timelineSemaphore);
                    if (result != VK_SUCCESS)
                    {
                        HandleVulkanResult(result, SR_FORMAT("Could not create device [{0}], as creation of timeline semaphore of queue [{1}] of family [{2}] failed", device.GetName(), i, queueDescription.family));
                        return VkResultToInstanceResult(result);
                    }
                    device.SetResourceName(queueDescription.timelineSemaphore, VK_OBJECT_TYPE_SEMAPHORE, SR_FORMAT("Timeline semaphore of queue [{0}] of family [{1}] of device [{2}]", i, queueDescription.family, device.GetName()));
                }
            }

            outQueueDescriptions = std::move(queueDescriptions);
            return InstanceResult::Success;
        }

        InstanceResult CreatePipelineLayouts(const VulkanDevice& device, const std::span<VkPipelineLayout> outPipelineLayouts)
        {
            // Set up pipeline layout create info (push constant ranges are to be updated)
            VkDescriptorSetLayout descriptorSetLayout = device.GetResourceTable().GetDescriptorSetLayout();
            VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo
            {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
                .setLayoutCount = 1,
                .pSetLayouts = &descriptorSetLayout,
                .pPushConstantRanges = nullptr
            };

            // Set up push constant range (size is to be updated)
            VkPushConstantRange pushConstantRange
            {
                .stageFlags = VK_SHADER_STAGE_ALL,
                .offset = 0,
                .size = 0
            };

            // Create layouts
            for (size i = 0; i < outPipelineLayouts.size(); i++)
            {
                pushConstantRange.size = static_cast<u32>(i * VulkanDevice::PUSH_CONSTANT_ALIGNMENT);
                pipelineLayoutCreateInfo.pushConstantRangeCount = i != 0;
                pipelineLayoutCreateInfo.pPushConstantRanges = i != 0 ? &pushConstantRange : nullptr;

                const VkResult result = device.GetFunctionTable().vkCreatePipelineLayout(device.GetVulkanDevice(), &pipelineLayoutCreateInfo, nullptr, &outPipelineLayouts[i]);
                if (result != VK_SUCCESS)
                {
                    HandleVulkanResult(result, SR_FORMAT("Could not create device [{0}], as creation of pipeline layout [{1}] failed", device.GetName(), i));
                    return VkResultToInstanceResult(result);
                }
                device.SetResourceName(outPipelineLayouts[i], VK_OBJECT_TYPE_PIPELINE_LAYOUT, SR_FORMAT("Pipeline layout [{0}] of device [{1}]", i, device.GetName()));
            }

            return InstanceResult::Success;
        }
    }

    /* --- CONSTRUCTORS --- */

    InstanceResult VulkanInstance::CreateDevice(const DeviceCreateInfo& createInfo, std::unique_ptr<Device>& outDevice) const
    {
        if (const InstanceResult result = RenderingInstance::CreateDevice(createInfo, outDevice); result != InstanceResult::Success)
            return result;

        // The selected device is counted as used right away, so that devices created concurrently see it is, and the device gives the count back once destroyed (which it also is if any step after this fails)
        std::optional<u32> selectedDescriptionIndex = std::nullopt;
        {
            u32 selectedDescriptionScore = 0;
            for (u32 i = 0; i < deviceDescriptions.size(); i++)
            {
                const VulkanDeviceDescription& description = deviceDescriptions[i];

                if (!DeviceDescriptionSatisfactory(description, createInfo.requirements))
                    continue;

                const u32 score = GetDeviceDescriptionScore(description);
                if (!selectedDescriptionIndex.has_value() || selectedDescriptionScore < score)
                {
                    selectedDescriptionIndex = i;
                    selectedDescriptionScore = score;
                }
            }

            if (!selectedDescriptionIndex.has_value())
            {
                SR_ERROR("Cannot create device [{0}], as rendering context [{1}] found no GPU on the system, which meets its requirements", createInfo.name, GetName());
                return InstanceResult::UnsupportedFeature;
            }

            deviceDescriptions[*selectedDescriptionIndex].referenceCount++;
        }

        auto device = std::unique_ptr<VulkanDevice>(new VulkanDevice());
        const VulkanDeviceDescription& description = deviceDescriptions[*selectedDescriptionIndex];

        device->name = createInfo.name;
        device->instance = this;
        device->descriptionIndex = *selectedDescriptionIndex;

        // Enable required features, and optional ones the device supports, along with extensions they (or none) need
        device->enabledFeatures = createInfo.requirements.features | static_cast<DeviceFeatures>(description.supportedFeatures & createInfo.optionalFeatures);

        device->extensions.reserve(description.extensions.size());
        for (const VulkanDeviceExtensionDescription& extension : description.extensions)
        {
            if (extension.features == DeviceFeatures::None || extension.features & device->enabledFeatures) device->extensions.emplace_back(extension.name);
        }

        // Set up features
        VkPhysicalDeviceShaderDrawParametersFeatures shaderDrawParametersFeatures
        {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_DRAW_PARAMETERS_FEATURES,
            .shaderDrawParameters = VK_TRUE
        };

        VkPhysicalDeviceTimelineSemaphoreFeaturesKHR timelineSemaphoreFeatures
        {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_FEATURES_KHR,
            .pNext = &shaderDrawParametersFeatures,
            .timelineSemaphore = VK_TRUE
        };

        VkPhysicalDeviceUniformBufferStandardLayoutFeaturesKHR uniformBufferStandardLayoutFeatures
        {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_UNIFORM_BUFFER_STANDARD_LAYOUT_FEATURES_KHR,
            .pNext = &timelineSemaphoreFeatures,
            .uniformBufferStandardLayout = VK_TRUE
        };

        VkPhysicalDeviceScalarBlockLayoutFeaturesEXT scalarBlockLayoutFeatures
        {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SCALAR_BLOCK_LAYOUT_FEATURES_EXT,
            .pNext = &uniformBufferStandardLayoutFeatures,
            .scalarBlockLayout = VK_TRUE
        };

        // NOTE: Some devices (such as NVIDIA's) cannot update uniform buffers after binding, so it is only requested where supported (see VulkanResourceTable, which checks for it), and some (mostly mobile) ones cannot index them non-uniformly either
        VkPhysicalDeviceDescriptorIndexingFeaturesEXT descriptorIndexingFeatures
        {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES_EXT,
            .pNext = &scalarBlockLayoutFeatures,
            .shaderUniformBufferArrayNonUniformIndexing = description.supportsUniformBufferNonUniformIndexing,
            .shaderSampledImageArrayNonUniformIndexing = VK_TRUE,
            .shaderStorageBufferArrayNonUniformIndexing = VK_TRUE,
            .shaderStorageImageArrayNonUniformIndexing = VK_TRUE,
            .descriptorBindingUniformBufferUpdateAfterBind = description.supportsUniformBufferUpdateAfterBind,
            .descriptorBindingSampledImageUpdateAfterBind = VK_TRUE,
            .descriptorBindingStorageImageUpdateAfterBind = VK_TRUE,
            .descriptorBindingStorageBufferUpdateAfterBind = VK_TRUE,
            .descriptorBindingUpdateUnusedWhilePending = VK_TRUE,
            .descriptorBindingPartiallyBound = VK_TRUE,
            .runtimeDescriptorArray = VK_TRUE
        };

        VkPhysicalDeviceFeatures2 features2
        {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
            .pNext = &descriptorIndexingFeatures,
            .features =
            {
                .sampleRateShading = description.features.sampleRateShading,
                .multiDrawIndirect = description.features.multiDrawIndirect,
                .drawIndirectFirstInstance = VK_TRUE,
                .fillModeNonSolid = device->IsFeatureEnabled(DeviceFeatures::WireframeShading) ? VK_TRUE : VK_FALSE,
                .samplerAnisotropy = description.features.samplerAnisotropy,
                .shaderStorageImageReadWithoutFormat = VK_TRUE,
                .shaderStorageImageWriteWithoutFormat = VK_TRUE
            }
        };

        #if SR_PLATFORM_APPLE
            VkPhysicalDevicePortabilitySubsetFeaturesKHR portabilitySubsetFeatures
            {
                .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PORTABILITY_SUBSET_FEATURES_KHR,
                .pNext = features2.pNext,
                .imageViewFormatSwizzle = VK_TRUE
            };
            if (device->IsExtensionLoaded(VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME)) features2.pNext = &portabilitySubsetFeatures;
        #endif

        // Set up every queue of every family with operations of use
        u32 maxFamilyQueueCount = 0;
        for (const VulkanQueueFamilyDescription& queueFamilyDescription : description.queueFamilyDescriptions) maxFamilyQueueCount = glm::max(maxFamilyQueueCount, queueFamilyDescription.queueCount);
        const std::vector<f32> queuePriorities(maxFamilyQueueCount, 1.0f);

        u32 queueCount = 0;
        std::vector<VkDeviceQueueCreateInfo> queueCreateInfos = { };
        queueCreateInfos.reserve(description.queueFamilyDescriptions.size());
        for (const VulkanQueueFamilyDescription& queueFamilyDescription : description.queueFamilyDescriptions)
        {
            if (queueFamilyDescription.operations == QueueOperations::None)
                continue;

            queueCreateInfos.push_back({
                .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                .queueFamilyIndex = queueFamilyDescription.family,
                .queueCount = queueFamilyDescription.queueCount,
                .pQueuePriorities = queuePriorities.data()
            });

            queueCount += queueCreateInfos.back().queueCount;
        }

        // Set up device create info
        const VkDeviceCreateInfo deviceCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
            .pNext = &features2,
            .queueCreateInfoCount = static_cast<u32>(queueCreateInfos.size()),
            .pQueueCreateInfos = queueCreateInfos.data(),
            .enabledLayerCount = 0,
            .ppEnabledLayerNames = nullptr,
            .enabledExtensionCount = static_cast<u32>(device->extensions.size()),
            .ppEnabledExtensionNames = device->extensions.data(),
            .pEnabledFeatures = nullptr
        };

        // Create device
        VkResult result = functionTable.vkCreateDevice(description.physicalDevice, &deviceCreateInfo, nullptr, &device->device);
        if (result != VK_SUCCESS)
        {
            HandleVulkanResult(result, SR_FORMAT("Could not create device [{0}]", createInfo.name));
            return VkResultToInstanceResult(result);
        }
        device->SetResourceName(device->device, VK_OBJECT_TYPE_DEVICE, SR_FORMAT("Logical device of device [{0}]", createInfo.name));
        device->SetResourceName(description.physicalDevice, VK_OBJECT_TYPE_PHYSICAL_DEVICE, description.name);

        // Load function pointers
        device->functionTable = LoadVulkanDeviceFunctionTable(device->device);

        const VmaVulkanFunctions vulkanFunctions
        {
            .vkGetInstanceProcAddr = vkGetInstanceProcAddr,
            .vkGetDeviceProcAddr = vkGetDeviceProcAddr,
            .vkGetPhysicalDeviceProperties = functionTable.vkGetPhysicalDeviceProperties,
            .vkGetPhysicalDeviceMemoryProperties = functionTable.vkGetPhysicalDeviceMemoryProperties,
            .vkAllocateMemory = device->functionTable.vkAllocateMemory,
            .vkFreeMemory = device->functionTable.vkFreeMemory,
            .vkMapMemory = device->functionTable.vkMapMemory,
            .vkUnmapMemory = device->functionTable.vkUnmapMemory,
            .vkFlushMappedMemoryRanges = device->functionTable.vkFlushMappedMemoryRanges,
            .vkInvalidateMappedMemoryRanges = device->functionTable.vkInvalidateMappedMemoryRanges,
            .vkBindBufferMemory = device->functionTable.vkBindBufferMemory,
            .vkBindImageMemory = device->functionTable.vkBindImageMemory,
            .vkGetBufferMemoryRequirements = device->functionTable.vkGetBufferMemoryRequirements,
            .vkGetImageMemoryRequirements = device->functionTable.vkGetImageMemoryRequirements,
            .vkCreateBuffer = device->functionTable.vkCreateBuffer,
            .vkDestroyBuffer = device->functionTable.vkDestroyBuffer,
            .vkCreateImage = device->functionTable.vkCreateImage,
            .vkDestroyImage = device->functionTable.vkDestroyImage,
            .vkCmdCopyBuffer = device->functionTable.vkCmdCopyBuffer,
            .vkGetBufferMemoryRequirements2KHR = device->functionTable.vkGetBufferMemoryRequirements2 != nullptr ? device->functionTable.vkGetBufferMemoryRequirements2 : device->functionTable.vkGetBufferMemoryRequirements2KHR,
            .vkGetImageMemoryRequirements2KHR = device->functionTable.vkGetImageMemoryRequirements2 != nullptr ? device->functionTable.vkGetImageMemoryRequirements2 : device->functionTable.vkGetImageMemoryRequirements2KHR,
            .vkBindBufferMemory2KHR = device->functionTable.vkBindBufferMemory2 != nullptr ? device->functionTable.vkBindBufferMemory2 : device->functionTable.vkBindBufferMemory2KHR,
            .vkBindImageMemory2KHR = device->functionTable.vkBindImageMemory2 != nullptr ? device->functionTable.vkBindImageMemory2 : device->functionTable.vkBindImageMemory2KHR,
            .vkGetPhysicalDeviceMemoryProperties2KHR = functionTable.vkGetPhysicalDeviceMemoryProperties2 != nullptr ? functionTable.vkGetPhysicalDeviceMemoryProperties2 : functionTable.vkGetPhysicalDeviceMemoryProperties2KHR,
            .vkGetDeviceBufferMemoryRequirements = device->functionTable.vkGetDeviceBufferMemoryRequirements,
            .vkGetDeviceImageMemoryRequirements = device->functionTable.vkGetDeviceImageMemoryRequirements,
            #if SR_PLATFORM_WINDOWS
                .vkGetMemoryWin32HandleKHR = device->functionTable.vkGetMemoryWin32HandleKHR,
            #endif
            .vkGetPhysicalDeviceProperties2KHR = functionTable.vkGetPhysicalDeviceProperties2 != nullptr ? functionTable.vkGetPhysicalDeviceProperties2 : functionTable.vkGetPhysicalDeviceProperties2KHR
        };

        // Set up allocator create info
        const VmaAllocatorCreateInfo vmaCreteInfo
        {
            .flags = (device->IsExtensionLoaded(VK_EXT_MEMORY_BUDGET_EXTENSION_NAME) ? static_cast<VmaAllocatorCreateFlags>(VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT) : 0),
            .physicalDevice = description.physicalDevice,
            .device = device->device,
            .pVulkanFunctions = &vulkanFunctions,
            .instance = instance,
            .vulkanApiVersion = VK_MAKE_API_VERSION(0, vulkanVersion.major, vulkanVersion.minor, vulkanVersion.patch)
        };

        // Create allocator
        result = vmaCreateAllocator(&vmaCreteInfo, &device->vmaAllocator);
        if (result != VK_SUCCESS)
        {
            HandleVulkanResult(result, SR_FORMAT("Could not create device [{0}], as creation of its memory allocator failed", createInfo.name));
            return VkResultToInstanceResult(result);
        }

        // Retrieve every queue, and create a timeline semaphore for each, as submissions to different queues execute in no particular order relative to each other, while values of a timeline semaphore must only ever increase
        if (const InstanceResult queueResult = LoadQueueDescriptions(*device, queueCreateInfos, queueCount, device->queueDescriptions); queueResult != InstanceResult::Success)
            return queueResult;

        // Create bindless resource table, which every pipeline layout uses
        if (const InstanceResult resourceTableResult = CreateResourceTable(*device, device->GetResourceTable()); resourceTableResult != InstanceResult::Success)
            return resourceTableResult;

        // Create all pipeline layout variants in advance (pipelines using input attachments would still need separate layout)
        if (const InstanceResult pipelineLayoutsResult = CreatePipelineLayouts(*device, device->pipelineLayouts); pipelineLayoutsResult != InstanceResult::Success)
            return pipelineLayoutsResult;

        outDevice = std::move(device);
        return InstanceResult::Success;
    }

    /* --- POLLING METHODS --- */

    /* --- GETTER METHODS --- */

    std::string_view VulkanDevice::GetHardwareName() const
    {
        return GetDescription().name;
    }

    Version VulkanDevice::GetBackendVersion() const
    {
        return GetDescription().vulkanVersion;
    }

    Version VulkanDevice::GetDriverVersion() const
    {
        return GetDescription().driverVersion;
    }

    DeviceLimits VulkanDevice::GetLimits() const
    {
        return GetDescription().limits;
    }

    DeviceMemoryUsage VulkanDevice::GetMemoryUsage() const
    {
        // Without VK_EXT_memory_budget, allocator only knows of its own allocations, and estimates budget from heap sizes
        std::array<VmaBudget, VK_MAX_MEMORY_HEAPS> budgets = { };
        vmaGetHeapBudgets(vmaAllocator, budgets.data());

        // Sum up heaps local to device, which are also those backed by system memory on integrated GPUs
        const VkPhysicalDeviceMemoryProperties* memoryProperties = nullptr;
        vmaGetMemoryProperties(vmaAllocator, &memoryProperties);

        DeviceMemoryUsage memoryUsage = { };
        for (u32 i = 0; i < memoryProperties->memoryHeapCount; i++)
        {
            if (!(memoryProperties->memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT))
                continue;

            memoryUsage.usedMemorySize += budgets[i].usage;
            memoryUsage.budgetMemorySize += budgets[i].budget;
        }

        return memoryUsage;
    }

    bool VulkanDevice::IsImageFormatSupported(const ImageFormat format, const ImageUsage usage) const
    {
        // Get format properties
        VkFormatProperties formatProperties = { };
        instance->GetFunctionTable().vkGetPhysicalDeviceFormatProperties(GetVulkanPhysicalDevice(), ImageFormatToVkFormat(format), &formatProperties);

        // Check support
        if (usage & ImageUsage::SourceMemory        && !(formatProperties.linearTilingFeatures  & VK_FORMAT_FEATURE_TRANSFER_SRC_BIT               )) return false;
        if (usage & ImageUsage::DestinationMemory   && !(formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_TRANSFER_DST_BIT               )) return false;
        if (usage & ImageUsage::Storage             && !(formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT              )) return false;
        if (usage & ImageUsage::Sample              && !(formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT              )) return false;
        if (usage & ImageUsage::Filter              && !(formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT)) return false;
        if (usage & ImageUsage::ColorAttachment     && !(formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT           )) return false;
        if (usage & ImageUsage::DepthAttachment     && !(formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT   )) return false;
        if (usage & ImageUsage::InputAttachment     && !(formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT              )) return false;
        return true;
    }

    VkResult VulkanDevice::SubmitToQueue(const VulkanQueueSubmitInfo& submitInfo, VulkanSemaphoreValue& outSignalledSemaphoreValue) const
    {
        const VulkanQueueDescription& queueDescription = queueDescriptions[submitInfo.queueIndex];

        // Every wait happens before all of the work of the submission
        std::vector<VkSemaphore> waitSemaphores(submitInfo.semaphoresToWait.size());
        std::vector<u64> waitValues(submitInfo.semaphoresToWait.size());
        const std::vector<VkPipelineStageFlags> waitStages(submitInfo.semaphoresToWait.size(), VK_PIPELINE_STAGE_ALL_COMMANDS_BIT);
        for (size i = 0; i < submitInfo.semaphoresToWait.size(); i++)
        {
            waitSemaphores[i] = submitInfo.semaphoresToWait[i].semaphore;
            waitValues[i] = submitInfo.semaphoresToWait[i].value;
        }

        // The value is only reserved once the queue is locked, so that values are signalled in the same order submissions are made in
        const std::lock_guard lock(queueDescription.mutex);
        const u64 signalValue = queueDescription.lastSignalValue + 1;

        std::vector<VkSemaphore> signalSemaphores = { queueDescription.timelineSemaphore };
        signalSemaphores.insert(signalSemaphores.end(), submitInfo.binarySemaphoresToSignal.begin(), submitInfo.binarySemaphoresToSignal.end());
        const std::vector<u64> signalValues(signalSemaphores.size(), signalValue); // Values of binary semaphores are ignored

        // Set up semaphore submit info
        const VkTimelineSemaphoreSubmitInfo semaphoreSubmitInfo
        {
            .sType = VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO,
            .waitSemaphoreValueCount = static_cast<u32>(waitValues.size()),
            .pWaitSemaphoreValues = waitValues.data(),
            .signalSemaphoreValueCount = static_cast<u32>(signalValues.size()),
            .pSignalSemaphoreValues = signalValues.data()
        };

        // Set up submit info
        const VkSubmitInfo vkSubmitInfo
        {
            .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
            .pNext = &semaphoreSubmitInfo,
            .waitSemaphoreCount = static_cast<u32>(waitSemaphores.size()),
            .pWaitSemaphores = waitSemaphores.data(),
            .pWaitDstStageMask = waitStages.data(),
            .commandBufferCount = static_cast<u32>(submitInfo.commandBuffers.size()),
            .pCommandBuffers = submitInfo.commandBuffers.data(),
            .signalSemaphoreCount = static_cast<u32>(signalSemaphores.size()),
            .pSignalSemaphores = signalSemaphores.data()
        };

        // Submit, and only count the value as used if it actually will be signalled
        const VkResult result = functionTable.vkQueueSubmit(queueDescription.queue, 1, &vkSubmitInfo, VK_NULL_HANDLE);
        if (result != VK_SUCCESS) return result;

        queueDescription.lastSignalValue = signalValue;
        outSignalledSemaphoreValue = { .semaphore = queueDescription.timelineSemaphore, .value = signalValue };
        return VK_SUCCESS;
    }

    VkResult VulkanDevice::PresentToQueue(const u32 queueIndex, const VkPresentInfoKHR& presentInfo) const
    {
        const VulkanQueueDescription& queueDescription = queueDescriptions[queueIndex];

        const std::lock_guard lock(queueDescription.mutex);
        return functionTable.vkQueuePresentKHR(queueDescription.queue, &presentInfo);
    }

    void VulkanDevice::WaitForQueuesIdle() const
    {
        for (size i = 0; i < queueDescriptions.size(); i++)
        {
            const VulkanQueueDescription& queueDescription = queueDescriptions[i];
            const std::lock_guard lock(queueDescription.mutex);

            const VkResult result = functionTable.vkQueueWaitIdle(queueDescription.queue);
            if (result != VK_SUCCESS) HandleVulkanResult(result, SR_FORMAT("Could not wait for queue [{0}] of family [{1}] of device [{2}] to become idle", i, queueDescription.family, GetName()));
        }
    }

    std::vector<VulkanSemaphoreValue> VulkanDevice::GetLastQueueSignalledSemaphoreValues() const
    {
        std::vector<VulkanSemaphoreValue> semaphoreValues(queueDescriptions.size());
        for (size i = 0; i < queueDescriptions.size(); i++)
        {
            const std::lock_guard lock(queueDescriptions[i].mutex);
            semaphoreValues[i] = { .semaphore = queueDescriptions[i].timelineSemaphore, .value = queueDescriptions[i].lastSignalValue };
        }

        return semaphoreValues;
    }

    bool VulkanDevice::IsExtensionLoaded(const std::string_view extensionName) const
    {
        return std::ranges::any_of(extensions, [extensionName](const char* loadedExtension) -> bool { return extensionName == loadedExtension; });
    }

    /* --- SETTER METHODS --- */

    bool VulkanDevice::SetResourceName(const VkPointerHandle resource, const VkObjectType type, const std::string_view name) const
    {
        return instance->SetResourceName(device, reinterpret_cast<VkNumericHandle>(resource), type, name);
    }

    bool VulkanDevice::SetResourceName(const VkNumericHandle resource, const VkObjectType type, const std::string_view name) const
    {
        return instance->SetResourceName(device, resource, type, name);
    }

    /* --- DESTRUCTOR --- */

    VulkanDevice::~VulkanDevice()
    {
        GetDescription().referenceCount--;

        for (const VkPipelineLayout& pipelineLayout : pipelineLayouts) functionTable.vkDestroyPipelineLayout(device, pipelineLayout, nullptr);

        functionTable.vkDestroyDescriptorSetLayout(device, resourceTable.descriptorSetLayout, nullptr);
        functionTable.vkDestroyDescriptorPool(device, resourceTable.descriptorPool, nullptr);

        for (const VulkanQueueDescription& queueDescription : queueDescriptions) functionTable.vkDestroySemaphore(device, queueDescription.timelineSemaphore, nullptr);

        vmaDestroyAllocator(vmaAllocator);
        functionTable.vkDestroyDevice(device, nullptr);
    }

    /* --- PRIVATE METHODS --- */

    InstanceResult VulkanInstance::CreateResourceTable(const VulkanDevice& device, VulkanResourceTable& outResourceTable) const
    {
        const DeviceLimits& limits = device.GetLimits();
        outResourceTable.device = &device;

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
            const VkResult result = device.GetFunctionTable().vkCreateDescriptorPool(device.GetVulkanDevice(), &descriptorPoolCreateInfo, nullptr, &outResourceTable.descriptorPool);
            if (result != VK_SUCCESS)
            {
                HandleVulkanResult(result, SR_FORMAT("Could not create device [{0}], as creation of descriptor pool of its resource table failed", device.GetName()));
                return VkResultToInstanceResult(result);
            }
            device.SetResourceName(outResourceTable.descriptorPool, VK_OBJECT_TYPE_DESCRIPTOR_POOL, SR_FORMAT("Descriptor Pool of Device [{0}]", device.GetName()));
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
            const std::array<VkDescriptorBindingFlagsEXT, descriptorSetBindings.size()> bindingFlags
            {
                device.GetDescription().supportsUniformBufferUpdateAfterBind ? BINDING_FLAGS : (BINDING_FLAGS & ~static_cast<VkDescriptorBindingFlagsEXT>(VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT_EXT)),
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
            const VkResult result = device.GetFunctionTable().vkCreateDescriptorSetLayout(device.GetVulkanDevice(), &descriptorSetLayoutCreateInfo, nullptr, &outResourceTable.descriptorSetLayout);
            if (result != VK_SUCCESS)
            {
                HandleVulkanResult(result, SR_FORMAT("Could not create device [{0}], as creation of descriptor set layout of its resource table failed", device.GetName()));
                return VkResultToInstanceResult(result);
            }
            device.SetResourceName(outResourceTable.descriptorSetLayout, VK_OBJECT_TYPE_DESCRIPTOR_SET_LAYOUT, SR_FORMAT("Bindless Descriptor Set Layout of Device [{0}]", device.GetName()));
        }

        // Allocate descriptor set
        {
            const VkDescriptorSetAllocateInfo descriptorSetAllocateInfo
            {
                .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
                .descriptorPool = outResourceTable.descriptorPool,
                .descriptorSetCount = 1,
                .pSetLayouts = &outResourceTable.descriptorSetLayout
            };

            const VkResult result = device.GetFunctionTable().vkAllocateDescriptorSets(device.GetVulkanDevice(), &descriptorSetAllocateInfo, &outResourceTable.descriptorSet);
            if (result != VK_SUCCESS)
            {
                HandleVulkanResult(result, SR_FORMAT("Could not create device [{0}], as allocation of descriptor set of its resource table failed", device.GetName()));
                return VkResultToInstanceResult(result);
            }
            device.SetResourceName(outResourceTable.descriptorSet, VK_OBJECT_TYPE_DESCRIPTOR_SET, SR_FORMAT("Bindless Descriptor Set of Device [{0}]", device.GetName()));
        }

        return InstanceResult::Success;
    }

}
