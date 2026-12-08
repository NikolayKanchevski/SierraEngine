//
// Created by Nikolay Kanchevski on 9.09.23.
//

#include <vulkan/vulkan.h>
#include "VulkanInstance.h"

#include "VulkanDevice.h"
#include "VulkanErrorHandler.h"

namespace Sierra
{

    namespace
    {
        struct VulkanInstanceLayer
        {
            std::string_view name;
            bool optional = false;
        };

        // NOTE: The validation layer is only requested (and only if present), while what it validates, and how it reports it, is left to the user, who configures it outside of the application,
        // through the Vulkan Configurator of the Vulkan SDK, a vk_layer_settings.txt (within the working directory, or at VK_LAYER_SETTINGS_PATH), or environment variables (any of which can also
        // disable it, or inject other layers)
        constexpr std::array<VulkanInstanceLayer, SR_ENABLE_LOGGING> REQUESTED_INSTANCE_LAYERS
        {
            #if SR_ENABLE_LOGGING
                VulkanInstanceLayer
                {
                    .name = "VK_LAYER_KHRONOS_validation",
                    .optional = true
                }
            #endif
        };

        struct VulkanInstanceExtension
        {
            std::string_view name;
            bool optional = false;
        };

        constexpr std::array REQUESTED_INSTANCE_EXTENSIONS
        {
            VulkanInstanceExtension
            {
                .name = VK_KHR_SURFACE_EXTENSION_NAME
            },
            VulkanInstanceExtension
            {
                .name = VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME
            },
            #if SR_ENABLE_LOGGING
                VulkanInstanceExtension
                {
                    .name = VK_EXT_DEBUG_UTILS_EXTENSION_NAME,
                    .optional = true
                },
            #endif
            #if SR_PLATFORM_WINDOWS
                VulkanInstanceExtension
                {
                    .name = VK_KHR_WIN32_SURFACE_EXTENSION_NAME
                }
            #elif SR_PLATFORM_LINUX
                // Windowing backend is only known at runtime, so either (or both) of these may be loaded
                VulkanInstanceExtension
                {
                    .name = VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME,
                    .optional = true
                },
                VulkanInstanceExtension
                {
                    .name = VK_KHR_XLIB_SURFACE_EXTENSION_NAME,
                    .optional = true
                }
            #elif SR_PLATFORM_ANDROID
                VulkanInstanceExtension
                {
                    .name = VK_KHR_ANDROID_SURFACE_EXTENSION_NAME
                }
            #elif SR_PLATFORM_APPLE
                VulkanInstanceExtension
                {
                    .name = VK_EXT_METAL_SURFACE_EXTENSION_NAME
                },
                VulkanInstanceExtension
                {
                    .name = VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME,
                    .optional = true
                }
            #endif
        };

        Version GetVulkanVersion()
        {
            // Retrieve version
            uint32 version = VK_API_VERSION_1_0;
            vkEnumerateInstanceVersion(&version);
            version &= 0xFFFFF000;

            #if SR_PLATFORM_APPLE
                // Apple can only translate Vulkan 1.2 through Vulkan
                if (version >= VK_API_VERSION_1_3)
                {
                    version = VK_API_VERSION_1_2;
                }
            #endif

            return Version({ static_cast<uint8>(VK_API_VERSION_MAJOR(version)), static_cast<uint8>(VK_API_VERSION_MINOR(version)), static_cast<uint8>(VK_API_VERSION_PATCH(version)) });
        }

        struct VulkanDeviceExtension
        {
            std::string_view name;
            bool optional = false;
            void* data = nullptr;
        };

        #if SR_PLATFORM_APPLE
            VkPhysicalDevicePortabilitySubsetFeaturesKHR portabilitySubsetFeatures
            {
                .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PORTABILITY_SUBSET_FEATURES_KHR,
                .imageViewFormatSwizzle = true
            };
        #endif

        VkPhysicalDeviceUniformBufferStandardLayoutFeaturesKHR uniformBufferStandardLayoutFeatures
        {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_UNIFORM_BUFFER_STANDARD_LAYOUT_FEATURES_KHR,
            .uniformBufferStandardLayout = true
        };

        VkPhysicalDeviceDescriptorIndexingFeaturesEXT descriptorIndexingFeatures
        {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES_EXT,
            .descriptorBindingUniformBufferUpdateAfterBind = VK_TRUE,
            .descriptorBindingSampledImageUpdateAfterBind = VK_TRUE,
            .descriptorBindingStorageImageUpdateAfterBind = VK_TRUE,
            .descriptorBindingStorageBufferUpdateAfterBind = VK_TRUE,
            .descriptorBindingUpdateUnusedWhilePending = VK_TRUE,
            .descriptorBindingPartiallyBound = VK_TRUE,
            .runtimeDescriptorArray = VK_TRUE
        };

        VkPhysicalDeviceTimelineSemaphoreFeaturesKHR timelineSemaphoreFeatures
        {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_FEATURES_KHR,
            .timelineSemaphore = VK_TRUE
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
                .name = VK_KHR_UNIFORM_BUFFER_STANDARD_LAYOUT_EXTENSION_NAME,
                .data = &uniformBufferStandardLayoutFeatures
            },
            VulkanDeviceExtension
            {
                // Core in Vulkan 1.2
                .name = VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME,
                .data = &descriptorIndexingFeatures
            },
            VulkanDeviceExtension
            {
                // Core in Vulkan 1.2
                .name = VK_KHR_TIMELINE_SEMAPHORE_EXTENSION_NAME,
                .data = &timelineSemaphoreFeatures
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
                    .optional = true,
                    .data = &portabilitySubsetFeatures
                },
            #endif
        };

        #if SR_ENABLE_LOGGING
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
        #endif
    }

    /* --- CONSTRUCTORS --- */

    VulkanInstance::VulkanInstance(const RenderingInstanceCreateInfo& createInfo)
        : VulkanResource(createInfo.name), RenderingInstance(createInfo), vulkanVersion(GetVulkanVersion())
    {
        // Optional MoltenVK features must be explicitly enabled prior to performing any API calls
        #if SR_PLATFORM_APPLE
            #if SR_ENABLE_LOGGING
                setenv("MVK_DEBUG", "1", true);
                // setenv("MVK_CONFIG_DEBUG", "1", true);
                // setenv("MVK_CONFIG_LOG_LEVEL", "4", true);
                // setenv("MVK_CONFIG_TRACE_VULKAN_CALLS", "1", true);
            #endif
            setenv("MVK_CONFIG_USE_METAL_ARGUMENT_BUFFERS", "2", true);
        #endif

        // Set up application info
        const VkApplicationInfo applicationInfo
        {
            .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
            .pApplicationName = createInfo.applicationName.data(),
            .applicationVersion = VK_MAKE_API_VERSION(0, createInfo.applicationVersion.major, createInfo.applicationVersion.minor, createInfo.applicationVersion.patch),
            .pEngineName = "Sierra Engine",
            .engineVersion = VK_MAKE_API_VERSION(0, SR_VERSION_MAJOR, SR_VERSION_MINOR, SR_VERSION_PATCH),
            .apiVersion = VK_MAKE_API_VERSION(0, vulkanVersion.major, vulkanVersion.minor, vulkanVersion.patch)
        };

        // Define extensions array
        uint32 extensionCount = 0;
        std::array<const char*, REQUESTED_INSTANCE_EXTENSIONS.size()> extensions = { };

        bool debugUtilsExtensionEnabled = false;
        bool portabilityEnumerationExtensionEnabled = false;
        if (!REQUESTED_INSTANCE_EXTENSIONS.empty())
        {
            // Retrieve supported extension count
            uint32 supportedExtensionCount = 0;
            vkEnumerateInstanceExtensionProperties(nullptr, &supportedExtensionCount, nullptr);

            // Retrieve supported extensions
            std::vector<VkExtensionProperties> supportedExtensions(supportedExtensionCount);
            vkEnumerateInstanceExtensionProperties(nullptr, &supportedExtensionCount, supportedExtensions.data());

            // Load extensions
            for (const VulkanInstanceExtension& requestedExtension : REQUESTED_INSTANCE_EXTENSIONS)
            {
                bool extensionFound = false;
                for (const VkExtensionProperties& supportedExtension : supportedExtensions)
                {
                    if (strcmp(requestedExtension.name.data(), supportedExtension.extensionName) == 0)
                    {
                        extensions[extensionCount] = requestedExtension.name.data();
                        extensionCount++;

                        debugUtilsExtensionEnabled = debugUtilsExtensionEnabled || requestedExtension.name == VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
                        #if defined(VK_KHR_portability_enumeration)
                            portabilityEnumerationExtensionEnabled = portabilityEnumerationExtensionEnabled || requestedExtension.name == VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME;
                        #endif

                        extensionFound = true;
                        break;
                    }
                }

                SR_THROW_IF(!extensionFound && !requestedExtension.optional, UnsupportedFeatureError(SR_FORMAT("Cannot create rendering context [{0}], as required Vulkan instance extension [{1}] is unsupported", createInfo.name, requestedExtension.name)));
            }
        }

        // Define layers array
        uint32 layerCount = 0;
        std::array<const char*, REQUESTED_INSTANCE_LAYERS.size()> layers = { };

        if (!REQUESTED_INSTANCE_LAYERS.empty())
        {
            // Retrieve supported layer count
            uint32 supportedLayerCount = 0;
            vkEnumerateInstanceLayerProperties(&supportedLayerCount, nullptr);

            // Retrieve supported layers
            std::vector<VkLayerProperties> supportedLayers(supportedLayerCount);
            vkEnumerateInstanceLayerProperties(&supportedLayerCount, supportedLayers.data());

            // Load layers
            for (const VulkanInstanceLayer& requestedLayer : REQUESTED_INSTANCE_LAYERS)
            {
                bool layerFound = false;
                for (const VkLayerProperties& supportedLayer : supportedLayers)
                {
                    if (strcmp(requestedLayer.name.data(), supportedLayer.layerName) == 0)
                    {
                        layers[layerCount] = requestedLayer.name.data();
                        layerCount++;

                        // NOTE: Only the first of the layers of a given name the loader finds is listed, which tells apart multiple installations of it (such as one of the Vulkan SDK, and one of the system)
                        SR_INFO("Enabling Vulkan instance layer [{0}] of version [{1}.{2}.{3}]", supportedLayer.layerName, VK_API_VERSION_MAJOR(supportedLayer.specVersion), VK_API_VERSION_MINOR(supportedLayer.specVersion), VK_API_VERSION_PATCH(supportedLayer.specVersion));

                        layerFound = true;
                        break;
                    }
                }

                SR_THROW_IF(!layerFound && !requestedLayer.optional, UnsupportedFeatureError(SR_FORMAT("Cannot create rendering context [{0}], as required Vulkan instance layer [{1}] is unsupported", createInfo.name, requestedLayer.name)));
            }
        }

        // Set up instance create info
        VkInstanceCreateInfo instanceCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
            .pNext = nullptr,
            #if defined(VK_KHR_portability_enumeration)
                .flags = static_cast<uint32>(portabilityEnumerationExtensionEnabled) * VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR,
            #endif
            .pApplicationInfo = &applicationInfo,
            .enabledLayerCount = layerCount,
            .ppEnabledLayerNames = layers.data(),
            .enabledExtensionCount = extensionCount,
            .ppEnabledExtensionNames = extensions.data()
        };

        #if SR_ENABLE_LOGGING
            VkDebugUtilsMessengerCreateInfoEXT debugMessengerCreateInfo = { };
            if (debugUtilsExtensionEnabled)
            {
                debugMessengerCreateInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
                debugMessengerCreateInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
                debugMessengerCreateInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
                debugMessengerCreateInfo.pfnUserCallback = DebugMessengerCallback;

                AddToPNextChain(&instanceCreateInfo, &debugMessengerCreateInfo);
            }
        #endif

        // Create instance
        VkResult result = vkCreateInstance(&instanceCreateInfo, nullptr, &instance);
        if (result != VK_SUCCESS) HandleVulkanError(result, SR_FORMAT("Could not create rendering context [{0}]", createInfo.name));

        // Save loaded extensions
        loadedExtensions.resize(extensionCount);
        for (size i = 0; i < extensionCount; i++)
        {
            loadedExtensions[i] = std::hash<std::string_view>{}(extensions[i]);
        }

        // Load function pointers
        functionTable = LoadVulkanInstanceFunctionTable(instance);

        #if SR_ENABLE_LOGGING
            if (debugUtilsExtensionEnabled)
            {
                result = functionTable.vkCreateDebugUtilsMessengerEXT(instance, &debugMessengerCreateInfo, nullptr, &debugMessenger);
                SR_WARNING_IF(result != VK_SUCCESS, "Could not create debug messenger for rendering context [{0}], despite required Vulkan extension being supported", createInfo.name);
            }
        #endif
    }

    /* --- POLLING METHODS --- */

    std::unique_ptr<Device> VulkanInstance::CreateDevice(const DeviceCreateInfo& createInfo) const
    {
        // Retrieve number of GPUs found
        uint32 physicalDeviceCount = 0;
        VkResult result = functionTable.vkEnumeratePhysicalDevices(instance, &physicalDeviceCount, nullptr);

        if (result != VK_SUCCESS) HandleVulkanError(result, SR_FORMAT("Rendering context [{0}] could not create requested device", createInfo.name));
        SR_THROW_IF(physicalDeviceCount <= 0, UnsupportedFeatureError(SR_FORMAT("Cannot create requested device, as rendering context [{0}] could not find any supported devices", createInfo.name)));

        // Retrieve GPUs
        std::vector<VkPhysicalDevice> physicalDevices(physicalDeviceCount);
        functionTable.vkEnumeratePhysicalDevices(instance, &physicalDeviceCount, physicalDevices.data());

        // Try dedicated GPUs first, so integrated ones are only picked when no dedicated one is suitable
        std::ranges::stable_partition(physicalDevices, [this](const VkPhysicalDevice physicalDevice) -> bool
        {
            VkPhysicalDeviceProperties physicalDeviceProperties = { };
            functionTable.vkGetPhysicalDeviceProperties(physicalDevice, &physicalDeviceProperties);
            return physicalDeviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU;
        });

        for (VkPhysicalDevice physicalDevice : physicalDevices)
        {
            // Define extensions
            uint32 extensionCount = 0;
            std::array<const char*, REQUESTED_DEVICE_EXTENSIONS.size()> extensions = { };

            // Set up device features
            VkPhysicalDeviceFeatures2 physicalDeviceFeatures { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 };
            functionTable.vkGetPhysicalDeviceFeatures(physicalDevice, &physicalDeviceFeatures.features);

            // Resources write themselves to the bindless descriptor set while it is bound to command buffers, which requires these features (devices lacking any are discarded)
            VkPhysicalDeviceUniformBufferStandardLayoutFeaturesKHR supportedBufferStandardLayoutFeatures = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_UNIFORM_BUFFER_STANDARD_LAYOUT_FEATURES_KHR };
            VkPhysicalDeviceDescriptorIndexingFeaturesEXT supportedDescriptorIndexingFeatures = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES_EXT, .pNext = &supportedBufferStandardLayoutFeatures };

            VkPhysicalDeviceFeatures2 supportedFeatures = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &supportedDescriptorIndexingFeatures };
            functionTable.vkGetPhysicalDeviceFeatures2(physicalDevice, &supportedFeatures);

            if (
                !supportedBufferStandardLayoutFeatures.uniformBufferStandardLayout ||
                !supportedDescriptorIndexingFeatures.runtimeDescriptorArray ||
                !supportedDescriptorIndexingFeatures.descriptorBindingPartiallyBound ||
                !supportedDescriptorIndexingFeatures.descriptorBindingUpdateUnusedWhilePending ||
                !supportedDescriptorIndexingFeatures.descriptorBindingSampledImageUpdateAfterBind ||
                !supportedDescriptorIndexingFeatures.descriptorBindingStorageImageUpdateAfterBind ||
                !supportedDescriptorIndexingFeatures.descriptorBindingStorageBufferUpdateAfterBind
            ) continue;

            // NOTE: Some devices (such as NVIDIA's) cannot update uniform buffers after binding, so it is only requested where supported (see VulkanDevice, which checks for it)
            descriptorIndexingFeatures.descriptorBindingUniformBufferUpdateAfterBind = supportedDescriptorIndexingFeatures.descriptorBindingUniformBufferUpdateAfterBind;

            // Define extensions array
            if constexpr (!REQUESTED_DEVICE_EXTENSIONS.empty())
            {
                // Retrieve supported extension count
                uint32 supportedExtensionCount = 0;
                functionTable.vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &supportedExtensionCount, nullptr);

                // Retrieve supported extensions
                std::vector<VkExtensionProperties> supportedExtensions(supportedExtensionCount);
                functionTable.vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &supportedExtensionCount, supportedExtensions.data());

                // Load extensions
                bool requiredExtensionsEnabled = true;
                for (const VulkanDeviceExtension& requestedExtension : REQUESTED_DEVICE_EXTENSIONS)
                {
                    bool extensionFound = false;
                    for (const VkExtensionProperties& supportedExtension : supportedExtensions)
                    {
                        if (std::string_view(requestedExtension.name) == supportedExtension.extensionName)
                        {
                            extensions[extensionCount] = requestedExtension.name.data();
                            extensionCount++;

                            if (requestedExtension.data != nullptr)
                            {
                                AddToPNextChain(&physicalDeviceFeatures, requestedExtension.data);
                            }

                            extensionFound = true;
                            break;
                        }
                    }

                    // If extension is unsupported but required discard device as a viable option
                    if (!extensionFound && !requestedExtension.optional)
                    {
                        requiredExtensionsEnabled = false;
                        break;
                    }
                }

                if (!requiredExtensionsEnabled) continue;
            }

            // Retrieve queue family properties count
            uint32 queueFamilyPropertiesCount = 0;
            functionTable.vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyPropertiesCount, nullptr);

            // Retrieve queue family properties
            std::vector<VkQueueFamilyProperties> queueFamilyProperties(queueFamilyPropertiesCount);
            functionTable.vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyPropertiesCount, queueFamilyProperties.data());

            uint32 queueCount = 0;
            std::array<VulkanQueueDescription, 10> queueDescriptions = { };

            // Find out queues for device
            bool graphicsQueueFound = false;
            bool computeQueueFound = false;
            bool transferQueueFound = false;
            for (size i = 0; i < queueFamilyProperties.size(); i++)
            {
                VulkanQueueDescription queueInfo
                {
                    .family = static_cast<uint32>(i),
                    .operations = QueueOperations::None
                };

                // NOTE: Spec says, that graphics and compute support implies support for transfer operations too
                if (queueFamilyProperties[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)
                {
                    queueInfo.operations |= (QueueOperations::Graphics | QueueOperations::Transfer);
                    graphicsQueueFound = true;
                }
                if (queueFamilyProperties[i].queueFlags & VK_QUEUE_COMPUTE_BIT)
                {
                    queueInfo.operations |= (QueueOperations::Compute | QueueOperations::Transfer);
                    computeQueueFound = true;
                }
                if (queueFamilyProperties[i].queueFlags & VK_QUEUE_TRANSFER_BIT)
                {
                    queueInfo.operations |= QueueOperations::Transfer;
                    transferQueueFound = true;
                }

                // If queue does not serve a useful purpose, discard it
                if (queueInfo.operations == QueueOperations::None)
                    continue;

                queueDescriptions[i] = queueInfo;
                queueCount++;
            }

            // Discard device if no queues are found to support graphics, compute, and transfer operations
            if (!graphicsQueueFound || !computeQueueFound || !transferQueueFound) continue;

            // Create device and get its limits
            std::unique_ptr<Device> device = std::make_unique<VulkanDevice>(*this, physicalDevice, std::span(extensions.data(), extensionCount), std::span(queueDescriptions.data(), queueCount), &physicalDeviceFeatures, createInfo);
            const DeviceLimits deviceLimits = device->GetLimits();

            // Check if device meets requirements
            if (
                createInfo.requirements.limits.maxUniformBufferMemorySize > deviceLimits.maxUniformBufferMemorySize                  ||
                createInfo.requirements.limits.uniformBufferCapacity > deviceLimits.uniformBufferCapacity                            ||
                createInfo.requirements.limits.maxStorageBufferMemorySize > deviceLimits.maxStorageBufferMemorySize                  ||
                createInfo.requirements.limits.storageBufferCapacity > deviceLimits.storageBufferCapacity                            ||
                createInfo.requirements.limits.maxLineImageDimensions > deviceLimits.maxLineImageDimensions                          ||
                createInfo.requirements.limits.maxPlaneImageDimensions > deviceLimits.maxPlaneImageDimensions                        ||
                createInfo.requirements.limits.maxVolumeImageDimensions > deviceLimits.maxVolumeImageDimensions                      ||
                createInfo.requirements.limits.maxCubeImageDimensions > deviceLimits.maxCubeImageDimensions                          ||
                createInfo.requirements.limits.sampledImageCapacity > deviceLimits.sampledImageCapacity                              ||
                createInfo.requirements.limits.storageImageCapacity > deviceLimits.storageImageCapacity                              ||
                createInfo.requirements.limits.samplerCapacity > deviceLimits.samplerCapacity                                        ||
                createInfo.requirements.limits.maxFramebufferWidth > deviceLimits.maxFramebufferWidth                                ||
                createInfo.requirements.limits.maxFramebufferHeight > deviceLimits.maxFramebufferHeight                              ||
                createInfo.requirements.limits.maxWorkGroupSize.x > deviceLimits.maxWorkGroupSize.x                                  ||
                createInfo.requirements.limits.maxWorkGroupSize.y > deviceLimits.maxWorkGroupSize.y                                  ||
                createInfo.requirements.limits.maxWorkGroupSize.z > deviceLimits.maxWorkGroupSize.z                                  ||
                createInfo.requirements.limits.highestImageSampling > deviceLimits.highestImageSampling                              ||
                createInfo.requirements.limits.highestSamplerAnisotropy > deviceLimits.highestSamplerAnisotropy
            )
            {
                continue;
            }

            SR_INFO("Using GPU [{0}] for device [{1}]", device->GetHardwareName(), device->GetName());
            return device;
        }

        SR_THROW(UnsupportedFeatureError(SR_FORMAT("Rendering context [{0}] failed to create device [{1}], as no supported GPU, which matches the specified requirements was found on the system", createInfo.name, createInfo.name)));
        return nullptr;
    }

    /* --- DESTRUCTOR --- */

    VulkanInstance::~VulkanInstance() noexcept
    {
        #if SR_ENABLE_LOGGING
            if (debugMessenger != VK_NULL_HANDLE) functionTable.vkDestroyDebugUtilsMessengerEXT(instance, debugMessenger, nullptr);
        #endif
        functionTable.vkDestroyInstance(instance, nullptr);
    }

}
