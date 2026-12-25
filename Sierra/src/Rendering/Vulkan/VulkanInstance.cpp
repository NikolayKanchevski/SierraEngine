//
// Created by Nikolay Kanchevski on 09.09.23.
//

#include <vulkan/vulkan.h>
#include "VulkanInstance.h"

#include "VulkanDevice.h"
#include "VulkanImage.h"
#include "VulkanErrors.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    InstanceResult VkResultToInstanceResult(const VkResult result)
    {
        switch (result)
        {
            case VK_SUCCESS:                        return InstanceResult::Success;
            case VK_ERROR_FEATURE_NOT_PRESENT:
            case VK_ERROR_EXTENSION_NOT_PRESENT:    return InstanceResult::UnsupportedFeature;
            default:                                break;
        }

        return InstanceResult::Unknown;
    }

    namespace
    {
        struct Layer
        {
            std::string_view name = { };
            bool optional = false;
        };

        constexpr std::array<Layer, SR_ENABLE_VALIDATION> REQUESTED_LAYERS
        {
            #if SR_ENABLE_VALIDATION
                Layer
                {
                    .name = "VK_LAYER_KHRONOS_validation",
                    .optional = true
                }
            #endif
        };

        struct InstanceExtension
        {
            std::string_view name = { };
            bool optional = false;
        };

        constexpr std::array REQUESTED_INSTANCE_EXTENSIONS
        {
            InstanceExtension
            {
                .name = VK_KHR_SURFACE_EXTENSION_NAME
            },
            InstanceExtension
            {
                .name = VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME
            },
            #if SR_ENABLE_LOGGING
                InstanceExtension
                {
                    .name = VK_EXT_DEBUG_UTILS_EXTENSION_NAME,
                    .optional = true
                },
            #endif
            #if SR_PLATFORM_WINDOWS
                InstanceExtension
                {
                    .name = VK_KHR_WIN32_SURFACE_EXTENSION_NAME
                }
            #elif SR_PLATFORM_LINUX
                // Windowing backend is only known at runtime, so either (or both) of these may be loaded
                InstanceExtension
                {
                    .name = VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME,
                    .optional = true
                },
                InstanceExtension
                {
                    .name = VK_KHR_XLIB_SURFACE_EXTENSION_NAME,
                    .optional = true
                }
            #elif SR_PLATFORM_ANDROID
                InstanceExtension
                {
                    .name = VK_KHR_ANDROID_SURFACE_EXTENSION_NAME
                }
            #elif SR_PLATFORM_APPLE
                InstanceExtension
                {
                    .name = VK_EXT_METAL_SURFACE_EXTENSION_NAME
                },
                InstanceExtension
                {
                    .name = VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME,
                    .optional = true
                }
            #endif
        };

        struct VulkanDeviceExtension
        {
            std::string_view name;
            bool optional = false;
            DeviceFeatures features = DeviceFeatures::None;
        };

        constexpr std::array REQUESTED_DEVICE_EXTENSIONS
        {
            VulkanDeviceExtension
            {
                // Core in Vulkan 1.0
                .name = VK_KHR_SWAPCHAIN_EXTENSION_NAME
            },
            VulkanDeviceExtension
            {
                // Core in Vulkan 1.1
                .name = VK_KHR_MAINTENANCE_1_EXTENSION_NAME
            },
            VulkanDeviceExtension
            {
                // Core in Vulkan 1.2
                .name = VK_KHR_UNIFORM_BUFFER_STANDARD_LAYOUT_EXTENSION_NAME
            },
            VulkanDeviceExtension
            {
                // Core in Vulkan 1.2
                .name = VK_EXT_SCALAR_BLOCK_LAYOUT_EXTENSION_NAME
            },
            VulkanDeviceExtension
            {
                // Core in Vulkan 1.2
                .name = VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME
            },
            VulkanDeviceExtension
            {
                // Core in Vulkan 1.2
                .name = VK_KHR_TIMELINE_SEMAPHORE_EXTENSION_NAME
            },
            VulkanDeviceExtension {
                // Core in Vulkan 1.1
                .name = VK_KHR_DEDICATED_ALLOCATION_EXTENSION_NAME,
                .optional = true
            },
            VulkanDeviceExtension {
                // Core in Vulkan 1.1
                .name = VK_KHR_BIND_MEMORY_2_EXTENSION_NAME,
                .optional = true
            },
            VulkanDeviceExtension {
                .name = VK_EXT_MEMORY_BUDGET_EXTENSION_NAME,
                .optional = true
            },
            #if SR_ENABLE_LOGGING
                VulkanDeviceExtension
                {
                    .name = VK_EXT_DEBUG_UTILS_EXTENSION_NAME,
                    .optional = true
                },
            #endif
            #if SR_PLATFORM_APPLE
                VulkanDeviceExtension
                {
                    .name = VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME,
                    .optional = true
                },
            #endif
        };

        [[nodiscard]] Version GetVulkanVersion()
        {
            // Retrieve version
            u32 version = VK_API_VERSION_1_0;
            vkEnumerateInstanceVersion(&version);
            version &= 0xFFFFF000;

            #if SR_PLATFORM_APPLE
            // Apple can only translate Vulkan 1.2 through Vulkan
            if (version >= VK_API_VERSION_1_3)
            {
                version = VK_API_VERSION_1_2;
            }
            #endif

            return { static_cast<u8>(VK_API_VERSION_MAJOR(version)), static_cast<u8>(VK_API_VERSION_MINOR(version)), static_cast<u8>(VK_API_VERSION_PATCH(version)) };
        }

        // NOTE: Callback is a function of its own, rather than a lambda, as calling conventions (such as __stdcall on Windows) cannot be specified for lambdas on every compiler
        VKAPI_ATTR VkBool32 VKAPI_CALL DebugMessengerCallback(const VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity, const VkDebugUtilsMessageTypeFlagsEXT messageType, const VkDebugUtilsMessengerCallbackDataEXT* callbackData, void*)
        {
            // NOTE: Which messages layers report is decided by the user's settings for them, so all are passed on, except for general information, which the loader floods with
            switch (messageSeverity)
            {
                case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
                {
                    if (messageType == VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT) break;
                    SR_INFO("Vulkan {0}", callbackData->pMessage);
                    break;
                }
                case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
                {
                    SR_WARNING("Vulkan {0}", callbackData->pMessage);
                    break;
                }
                case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
                {
                    SR_ERROR("Vulkan {0}", callbackData->pMessage);
                    break;
                }
                default:
                {
                    break;
                }
            }

            return VK_FALSE;
        }

        [[nodiscard]] DeviceType VkPhysicalDeviceTypeToDeviceType(const VkPhysicalDeviceType type)
        {
            switch (type)
            {
                case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: return DeviceType::Integrated;
                case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:   return DeviceType::Discrete;
                case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:    return DeviceType::Virtual;
                case VK_PHYSICAL_DEVICE_TYPE_CPU:            return DeviceType::CPU;
                default:                                     break;
            }

            return DeviceType::Unknown;
        }

        [[nodiscard]] ImageSampling VkSampleCountFlagsToImageSampling(const VkSampleCountFlags flags)
        {
            if (flags & VK_SAMPLE_COUNT_64_BIT) return ImageSampling::x64;
            if (flags & VK_SAMPLE_COUNT_32_BIT) return ImageSampling::x32;
            if (flags & VK_SAMPLE_COUNT_16_BIT) return ImageSampling::x16;
            if (flags & VK_SAMPLE_COUNT_8_BIT) return ImageSampling::x8;
            if (flags & VK_SAMPLE_COUNT_4_BIT) return ImageSampling::x4;
            if (flags & VK_SAMPLE_COUNT_2_BIT) return ImageSampling::x2;
            return ImageSampling::x1;
        }

        [[nodiscard]] SamplerAnisotropy FloatToSamplerAnisotropy(const f32 anisotropy)
        {
            if (anisotropy >= 64.0f) return SamplerAnisotropy::x64;
            if (anisotropy >= 32.0f) return SamplerAnisotropy::x32;
            if (anisotropy >= 16.0f) return SamplerAnisotropy::x16;
            if (anisotropy >= 8.0f) return SamplerAnisotropy::x8;
            if (anisotropy >= 4.0f) return SamplerAnisotropy::x4;
            if (anisotropy >= 2.0f) return SamplerAnisotropy::x2;
            return SamplerAnisotropy::x1;
        }

        [[nodiscard]] DeviceLimits VkPhysicalDevicePropertiesToDeviceLimits(const VkPhysicalDeviceProperties& properties, const VkPhysicalDeviceDescriptorIndexingPropertiesEXT& indexingProperties, const VkPhysicalDeviceFeatures& features)
        {
            return
            {
                .uniformBufferCapacity = glm::min(indexingProperties.maxPerStageDescriptorUpdateAfterBindUniformBuffers, VulkanResourceTable::MAX_UNIFORM_BUFFERS_PER_RESOURCE_TABLE),
                .maxStorageBufferMemorySize = properties.limits.maxStorageBufferRange,
                .storageBufferCapacity = glm::min(indexingProperties.maxPerStageDescriptorUpdateAfterBindStorageBuffers, VulkanResourceTable::MAX_STORAGE_BUFFERS_PER_RESOURCE_TABLE),
                .maxLineImageDimensions = properties.limits.maxImageDimension1D,
                .maxPlaneImageDimensions = properties.limits.maxImageDimension2D,
                .maxVolumeImageDimensions = properties.limits.maxImageDimension3D,
                .maxCubeImageDimensions = properties.limits.maxImageDimensionCube,
                .sampledImageCapacity = glm::min(indexingProperties.maxPerStageDescriptorUpdateAfterBindSampledImages, VulkanResourceTable::MAX_SAMPLED_IMAGES_PER_RESOURCE_TABLE),
                .storageImageCapacity = glm::min(indexingProperties.maxPerStageDescriptorUpdateAfterBindStorageImages, VulkanResourceTable::MAX_STORAGE_IMAGES_PER_RESOURCE_TABLE),
                .samplerCapacity = glm::min(indexingProperties.maxPerStageDescriptorUpdateAfterBindSamplers, VulkanResourceTable::MAX_SAMPLERS_PER_RESOURCE_TABLE),
                .maxFramebufferWidth = properties.limits.maxFramebufferWidth,
                .maxFramebufferHeight = properties.limits.maxFramebufferHeight,
                .maxDrawIndirectCount = features.multiDrawIndirect == VK_TRUE ? properties.limits.maxDrawIndirectCount : 1, // Without multi-draw, every indirect draw is its own call
                .maxWorkGroupSize = { properties.limits.maxComputeWorkGroupSize[0], properties.limits.maxComputeWorkGroupSize[1], properties.limits.maxComputeWorkGroupSize[2] },
                .maxWorkGroupCount = { properties.limits.maxComputeWorkGroupCount[0], properties.limits.maxComputeWorkGroupCount[1], properties.limits.maxComputeWorkGroupCount[2] },
                .highestImageSampling = VkSampleCountFlagsToImageSampling(properties.limits.framebufferColorSampleCounts & properties.limits.framebufferDepthSampleCounts & properties.limits.sampledImageDepthSampleCounts),
                .highestSamplerAnisotropy = features.samplerAnisotropy == VK_TRUE ? FloatToSamplerAnisotropy(properties.limits.maxSamplerAnisotropy) : SamplerAnisotropy::x1
            };
        }

        [[nodiscard]] bool VkPhysicalDeviceFeaturesSatisfactory(const VkPhysicalDeviceFeatures& features, const VkPhysicalDeviceShaderDrawParametersFeatures& shaderDrawParametersFeatures, const VkPhysicalDeviceUniformBufferStandardLayoutFeaturesKHR& standardLayoutFeatures, const VkPhysicalDeviceScalarBlockLayoutFeaturesEXT& scalarBlockLayoutFeatures, const VkPhysicalDeviceTimelineSemaphoreFeaturesKHR& timelineSemaphoreFeatures, const VkPhysicalDeviceDescriptorIndexingFeaturesEXT& indexingFeatures)
        {
            return
                shaderDrawParametersFeatures.shaderDrawParameters &&
                features.drawIndirectFirstInstance &&
                features.shaderStorageImageReadWithoutFormat &&
                features.shaderStorageImageWriteWithoutFormat &&
                standardLayoutFeatures.uniformBufferStandardLayout &&
                scalarBlockLayoutFeatures.scalarBlockLayout &&
                timelineSemaphoreFeatures.timelineSemaphore &&
                indexingFeatures.runtimeDescriptorArray &&
                indexingFeatures.shaderSampledImageArrayNonUniformIndexing &&
                indexingFeatures.shaderStorageImageArrayNonUniformIndexing &&
                indexingFeatures.shaderStorageBufferArrayNonUniformIndexing &&
                indexingFeatures.descriptorBindingPartiallyBound &&
                indexingFeatures.descriptorBindingUpdateUnusedWhilePending &&
                indexingFeatures.descriptorBindingSampledImageUpdateAfterBind &&
                indexingFeatures.descriptorBindingStorageImageUpdateAfterBind &&
                indexingFeatures.descriptorBindingStorageBufferUpdateAfterBind
            ;
        }

        [[nodiscard]] bool VkPhysicalDeviceExtensionsSatisfactory(const std::span<const VkExtensionProperties> extensions)
        {
            return std::ranges::all_of(REQUESTED_DEVICE_EXTENSIONS, [&extensions](const VulkanDeviceExtension& requestedExtension) -> bool
            {
                if (requestedExtension.optional)
                    return true;

                return std::ranges::any_of(extensions, [&requestedExtension](const VkExtensionProperties& extension) -> bool
                {
                    return std::string_view(extension.extensionName) == requestedExtension.name;
                });
            });
        }

        [[nodiscard]] bool IsDeviceExtensionSupported(const std::span<const VkExtensionProperties> extensions, const std::string_view extensionName)
        {
            return std::ranges::any_of(extensions, [extensionName](const VkExtensionProperties& extension) -> bool { return std::string_view(extension.extensionName) == extensionName; });
        }

        [[nodiscard]] std::vector<VulkanDeviceExtensionDescription> GetSupportedRequestedDeviceExtensions(const std::span<const VkExtensionProperties> extensions)
        {
            std::vector<VulkanDeviceExtensionDescription> supportedExtensions = { };
            supportedExtensions.reserve(REQUESTED_DEVICE_EXTENSIONS.size());

            for (const VulkanDeviceExtension& requestedExtension : REQUESTED_DEVICE_EXTENSIONS)
            {
                if (IsDeviceExtensionSupported(extensions, requestedExtension.name)) supportedExtensions.push_back({ .name = requestedExtension.name.data(), .features = requestedExtension.features });
            }

            return supportedExtensions;
        }

        [[nodiscard]] u64 GetDeviceLocalMemorySize(const VkPhysicalDeviceMemoryProperties& memoryProperties)
        {
            u64 memorySize = 0;
            for (u32 i = 0; i < memoryProperties.memoryHeapCount; i++)
            {
                if (memoryProperties.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) memorySize += memoryProperties.memoryHeaps[i].size;
            }

            return memorySize;
        }

        [[nodiscard]] std::vector<VulkanDeviceDescription> LoadDeviceDescriptions(const VulkanInstanceFunctionTable& functionTable, const std::span<VkPhysicalDevice> physicalDevices)
        {
            std::vector<VulkanDeviceDescription> deviceDescriptions(physicalDevices.size());
            for (size i = 0; i < deviceDescriptions.size(); i++)
            {
                const VkPhysicalDevice physicalDevice = physicalDevices[i];
                VulkanDeviceDescription& description = deviceDescriptions[i];

                VkPhysicalDeviceDescriptorIndexingPropertiesEXT indexingProperties { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_PROPERTIES_EXT };
                VkPhysicalDeviceProperties2 properties2 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2_KHR, .pNext = &indexingProperties };

                functionTable.vkGetPhysicalDeviceProperties2(physicalDevice, &properties2);
                const VkPhysicalDeviceProperties& properties = properties2.properties;

                // Retrieve supported extension count
                u32 deviceExtensionCount = 0;
                functionTable.vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &deviceExtensionCount, nullptr);

                // Retrieve supported extensions
                std::vector<VkExtensionProperties> deviceExtensions(deviceExtensionCount);
                functionTable.vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &deviceExtensionCount, deviceExtensions.data());

                // Set up device features
                VkPhysicalDeviceShaderDrawParametersFeatures shaderDrawParametersFeatures = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_DRAW_PARAMETERS_FEATURES };
                VkPhysicalDeviceUniformBufferStandardLayoutFeaturesKHR standardLayoutFeatures = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_UNIFORM_BUFFER_STANDARD_LAYOUT_FEATURES_KHR, .pNext = &shaderDrawParametersFeatures };
                VkPhysicalDeviceScalarBlockLayoutFeaturesEXT scalarBlockLayoutFeatures = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SCALAR_BLOCK_LAYOUT_FEATURES_EXT, .pNext = &standardLayoutFeatures };
                VkPhysicalDeviceTimelineSemaphoreFeaturesKHR timelineSemaphoreFeatures = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_FEATURES_KHR, .pNext = &scalarBlockLayoutFeatures };
                VkPhysicalDeviceDescriptorIndexingFeaturesEXT indexingFeatures = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES_EXT, .pNext = &timelineSemaphoreFeatures };
                VkPhysicalDeviceFeatures2 features2 { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &indexingFeatures };

                functionTable.vkGetPhysicalDeviceFeatures2(physicalDevice, &features2);
                const VkPhysicalDeviceFeatures& features = features2.features;

                DeviceFeatures supportedFeatures = DeviceFeatures::None;
                if (properties.limits.timestampComputeAndGraphics) supportedFeatures |= DeviceFeatures::TimestampQueries;
                if (features.fillModeNonSolid) supportedFeatures |= DeviceFeatures::WireframeShading;

                VkPhysicalDeviceMemoryProperties2 memoryProperties2 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2 };
                functionTable.vkGetPhysicalDeviceMemoryProperties2(physicalDevice, &memoryProperties2);
                const VkPhysicalDeviceMemoryProperties& memoryProperties = memoryProperties2.memoryProperties;

                // Retrieve queue family properties count
                u32 queueFamilyPropertiesCount = 0;
                functionTable.vkGetPhysicalDeviceQueueFamilyProperties2(physicalDevice, &queueFamilyPropertiesCount, nullptr);

                // Retrieve queue family properties
                std::vector<VkQueueFamilyProperties2> queueFamilyProperties(queueFamilyPropertiesCount, { .sType = VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2 });
                functionTable.vkGetPhysicalDeviceQueueFamilyProperties2(physicalDevice, &queueFamilyPropertiesCount, queueFamilyProperties.data());

                QueueOperations deviceOperations = QueueOperations::None;
                std::vector<VulkanQueueFamilyDescription> queueFamilyDescriptions(queueFamilyProperties.size());
                for (size j = 0; j < queueFamilyProperties.size(); j++)
                {
                    const VkQueueFamilyProperties& queueFamily = queueFamilyProperties[j].queueFamilyProperties;

                    // NOTE: Spec says, that graphics and compute support implies support for transfer operations too
                    QueueOperations operations = QueueOperations::None;
                    if (queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT)
                    {
                        operations |= (QueueOperations::Graphics | QueueOperations::Transfer);
                        deviceOperations |= (QueueOperations::Graphics | QueueOperations::Transfer);
                    }
                    if (queueFamily.queueFlags & VK_QUEUE_COMPUTE_BIT)
                    {
                        operations |= (QueueOperations::Compute | QueueOperations::Transfer);
                        deviceOperations |= (QueueOperations::Compute | QueueOperations::Transfer);
                    }
                    if (queueFamily.queueFlags & VK_QUEUE_TRANSFER_BIT)
                    {
                        operations |= QueueOperations::Transfer;
                        deviceOperations |= QueueOperations::Transfer;
                    }

                    queueFamilyDescriptions[j] =
                    {
                        .family = static_cast<u32>(j),
                        .operations = operations,
                        .queueCount = queueFamily.queueCount,
                        .timestampValidBits = queueFamily.timestampValidBits
                    };
                }

                description =
                {
                    .name = std::string(properties.deviceName),
                    .vulkanVersion = { static_cast<u8>(VK_API_VERSION_MAJOR(properties.apiVersion)), static_cast<u8>(VK_API_VERSION_MINOR(properties.apiVersion)), static_cast<u8>(VK_API_VERSION_PATCH(properties.apiVersion)) },
                    .driverVersion = { static_cast<u8>(VK_API_VERSION_MAJOR(properties.driverVersion)), static_cast<u8>(VK_API_VERSION_MINOR(properties.driverVersion)), static_cast<u8>(VK_API_VERSION_PATCH(properties.driverVersion)) },
                    .type = VkPhysicalDeviceTypeToDeviceType(properties.deviceType),
                    .limits = VkPhysicalDevicePropertiesToDeviceLimits(properties, indexingProperties, features),
                    .deviceLocalMemorySize = GetDeviceLocalMemorySize(memoryProperties),
                    .timestampPeriod = properties.limits.timestampPeriod,
                    .supportsRequiredFeatures = VkPhysicalDeviceFeaturesSatisfactory(features, shaderDrawParametersFeatures, standardLayoutFeatures, scalarBlockLayoutFeatures, timelineSemaphoreFeatures, indexingFeatures),
                    .supportsRequiredExtensions = VkPhysicalDeviceExtensionsSatisfactory(deviceExtensions),
                    .features = features,
                    .supportsUniformBufferUpdateAfterBind = indexingFeatures.descriptorBindingUniformBufferUpdateAfterBind == VK_TRUE,
                    .supportsUniformBufferNonUniformIndexing = indexingFeatures.shaderUniformBufferArrayNonUniformIndexing == VK_TRUE,
                    .extensions = GetSupportedRequestedDeviceExtensions(deviceExtensions),
                    .supportedFeatures = supportedFeatures,
                    .operations = deviceOperations,
                    .queueFamilyDescriptions = std::move(queueFamilyDescriptions),
                    .physicalDevice = physicalDevice,
                    .referenceCount = 0
                };
            }

            return deviceDescriptions;
        }

    }

    /* --- CONSTRUCTORS --- */

    VulkanInstance::VulkanInstance(const RenderingInstanceCreateInfo& createInfo)
        : RenderingInstance(createInfo), VulkanResource(createInfo.name), vulkanVersion(GetVulkanVersion())
    {
        // Optional MoltenVK features must be explicitly enabled prior to performing any API calls
        #if SR_PLATFORM_APPLE
            #if SR_ENABLE_VALIDATION
                setenv("MVK_DEBUG", "1", true);
                setenv("MVK_CONFIG_LOG_LEVEL", "2", true);
                // setenv("MVK_CONFIG_DEBUG", "1", true);
                // setenv("MVK_CONFIG_TRACE_VULKAN_CALLS", "1", true);
            #endif
            setenv("MVK_CONFIG_USE_METAL_ARGUMENT_BUFFERS", "2", true);
        #endif

        // Set up application info
        const std::string applicationName = std::string(createInfo.applicationName);
        const VkApplicationInfo applicationInfo
        {
            .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
            .pApplicationName = applicationName.c_str(),
            .applicationVersion = VK_MAKE_API_VERSION(0, createInfo.applicationVersion.major, createInfo.applicationVersion.minor, createInfo.applicationVersion.patch),
            .pEngineName = "Sierra Engine",
            .engineVersion = VK_MAKE_API_VERSION(0, SR_VERSION_MAJOR, SR_VERSION_MINOR, SR_VERSION_PATCH),
            .apiVersion = VK_MAKE_API_VERSION(0, vulkanVersion.major, vulkanVersion.minor, vulkanVersion.patch)
        };

        u32 extensionCount = 0;
        std::array<const char*, REQUESTED_INSTANCE_EXTENSIONS.size()> extensions = { };
        bool portabilityEnumerationExtensionEnabled = false;
        bool debugUtilsExtensionEnabled = false;

        if constexpr (!REQUESTED_INSTANCE_EXTENSIONS.empty())
        {
            // Retrieve supported extension count
            u32 supportedExtensionCount = 0;
            vkEnumerateInstanceExtensionProperties(nullptr, &supportedExtensionCount, nullptr);

            // Retrieve supported extensions
            std::vector<VkExtensionProperties> supportedExtensions(supportedExtensionCount);
            vkEnumerateInstanceExtensionProperties(nullptr, &supportedExtensionCount, supportedExtensions.data());

            const bool extensionsSatisfactory = std::ranges::all_of(REQUESTED_INSTANCE_EXTENSIONS, [&supportedExtensions, &extensionCount, &extensions, &portabilityEnumerationExtensionEnabled, &debugUtilsExtensionEnabled](const InstanceExtension& requestedExtension) -> bool
            {
                const auto iterator = std::ranges::find_if(supportedExtensions, [&requestedExtension](const VkExtensionProperties& extension) -> bool { return std::string_view(extension.extensionName) == requestedExtension.name; });
                if (iterator == supportedExtensions.end()) return requestedExtension.optional;

                extensions[extensionCount] = requestedExtension.name.data();
                extensionCount++;

                portabilityEnumerationExtensionEnabled = portabilityEnumerationExtensionEnabled || requestedExtension.name == VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME;
                debugUtilsExtensionEnabled = debugUtilsExtensionEnabled || requestedExtension.name == VK_EXT_DEBUG_UTILS_EXTENSION_NAME;

                SR_INFO("Enabling Vulkan instance extension [{0}] of version [{1}.{2}.{3}]", iterator->extensionName, VK_API_VERSION_MAJOR(iterator->specVersion), VK_API_VERSION_MINOR(iterator->specVersion), VK_API_VERSION_PATCH(iterator->specVersion));
                return true;
            });
            SR_THROW_IF(!extensionsSatisfactory, UnsupportedFeatureError(SR_FORMAT("Cannot create Vulkan instance [{0}], as required extensions are unsupported", createInfo.name)));
        }

        // Define layers array
        u32 layerCount = 0;
        std::array<const char*, REQUESTED_LAYERS.size()> layers = { };

        if constexpr (!REQUESTED_LAYERS.empty())
        {
            // Retrieve supported layer count
            u32 supportedLayerCount = 0;
            vkEnumerateInstanceLayerProperties(&supportedLayerCount, nullptr);

            // Retrieve supported layers
            std::vector<VkLayerProperties> supportedLayers(supportedLayerCount);
            vkEnumerateInstanceLayerProperties(&supportedLayerCount, supportedLayers.data());

            const bool layersSatisfactory = std::ranges::all_of(REQUESTED_LAYERS, [&supportedLayers, &layerCount, &layers](const Layer& requestedLayer) -> bool
            {
                const auto iterator = std::ranges::find_if(supportedLayers, [&requestedLayer](const VkLayerProperties& layer) -> bool { return std::string_view(layer.layerName) == requestedLayer.name; });
                if (iterator == supportedLayers.end()) return requestedLayer.optional;

                layers[layerCount] = requestedLayer.name.data();
                layerCount++;

                SR_INFO("Enabling Vulkan instance layer [{0}] of version [{1}.{2}.{3}]", iterator->layerName, VK_API_VERSION_MAJOR(iterator->specVersion), VK_API_VERSION_MINOR(iterator->specVersion), VK_API_VERSION_PATCH(iterator->specVersion));
                return true;
            });
            SR_THROW_IF(!layersSatisfactory, UnsupportedFeatureError(SR_FORMAT("Cannot create Vulkan instance [{0}], as required layers are unsupported", createInfo.name)));
        }

        // Set up instance create info
        VkInstanceCreateInfo instanceCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
            .pNext = nullptr,
            #if defined(VK_KHR_portability_enumeration)
                .flags = static_cast<u32>(portabilityEnumerationExtensionEnabled) * VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR,
            #endif
            .pApplicationInfo = &applicationInfo,
            .enabledLayerCount = layerCount,
            .ppEnabledLayerNames = layers.data(),
            .enabledExtensionCount = extensionCount,
            .ppEnabledExtensionNames = extensions.data()
        };

        VkDebugUtilsMessengerCreateInfoEXT debugMessengerCreateInfo = { };
        if (debugUtilsExtensionEnabled)
        {
            debugMessengerCreateInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
            debugMessengerCreateInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
            debugMessengerCreateInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
            debugMessengerCreateInfo.pfnUserCallback = DebugMessengerCallback;
            instanceCreateInfo.pNext = &debugMessengerCreateInfo;
        }

        // Create instance
        if (const VkResult result = vkCreateInstance(&instanceCreateInfo, nullptr, &instance); result != VK_SUCCESS)
        {
            HandleVulkanResult(result, SR_FORMAT("Could not create instance [{0}]", createInfo.name));
            std::exit(EXIT_FAILURE);
        }

        // Load function pointers
        functionTable = LoadVulkanInstanceFunctionTable(instance);

        if (debugUtilsExtensionEnabled)
        {
            const VkResult result = functionTable.vkCreateDebugUtilsMessengerEXT(instance, &debugMessengerCreateInfo, nullptr, &debugMessenger);
            SR_WARNING_IF(result != VK_SUCCESS, "Could not create debug messenger for instance [{0}]", createInfo.name);
        }

        // Retrieve number of GPUs found
        u32 physicalDeviceCount = 0;
        functionTable.vkEnumeratePhysicalDevices(instance, &physicalDeviceCount, nullptr);

        // Retrieve GPUs
        std::vector<VkPhysicalDevice> physicalDevices(physicalDeviceCount);
        functionTable.vkEnumeratePhysicalDevices(instance, &physicalDeviceCount, physicalDevices.data());
        deviceDescriptions = LoadDeviceDescriptions(functionTable, physicalDevices);
    }

    /* --- POLLING METHODS --- */

    /* --- SETTER METHODS --- */

    bool VulkanInstance::SetResourceName(const VkDevice device, const VkPointerHandle resource, const VkObjectType type, const std::string_view name) const
    {
        return SetResourceName(device, reinterpret_cast<VkNumericHandle>(resource), type, name);
    }

    bool VulkanInstance::SetResourceName(const VkDevice device, const VkNumericHandle resource, const VkObjectType type, const std::string_view name) const
    {
        if (debugMessenger == nullptr || name.empty())
            return false;

        // Set up object name info
        const std::string objectName = std::string(name);
        const VkDebugUtilsObjectNameInfoEXT objectNameInfo
        {
            .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT,
            .objectType = type,
            .objectHandle = static_cast<u64>(resource),
            .pObjectName = objectName.c_str()
        };

        // Assign resource name
        return functionTable.vkSetDebugUtilsObjectNameEXT(device, &objectNameInfo) == VK_SUCCESS;
    }

    /* --- DESTRUCTOR --- */

    VulkanInstance::~VulkanInstance()
    {
        functionTable.vkDestroyDebugUtilsMessengerEXT(instance, debugMessenger, nullptr);
        functionTable.vkDestroyInstance(instance, nullptr);
    }

}
