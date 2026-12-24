//
// Created by Nikolay Kanchevski on 09.09.23.
//

#pragma once

#include "../RenderingInstance.h"
#include "VulkanResource.h"

#include "VulkanInstanceFunctionTable.h"
#include "VulkanResourceTable.h"

namespace Sierra
{

    struct VulkanQueueFamilyDescription
    {
        u32 family = 0;
        QueueOperations operations = QueueOperations::None;
        u32 queueCount = 0;
        u32 timestampValidBits = 0;
    };

    struct VulkanDeviceExtensionDescription
    {
        const char* name = nullptr;
        DeviceFeatures features = DeviceFeatures::None;
    };

    struct VulkanDeviceDescription
    {
        std::string name = { };
        Version vulkanVersion = { };
        Version driverVersion = { };

        DeviceType type = DeviceType::Unknown;
        DeviceLimits limits = { };
        u64 deviceLocalMemorySize = 0;
        f32 timestampPeriod = 0.0f;

        bool supportsRequiredFeatures = false;
        bool supportsRequiredExtensions = false;

        VkPhysicalDeviceFeatures features = { };
        bool supportsUniformBufferUpdateAfterBind = false;
        bool supportsUniformBufferNonUniformIndexing = false;
        std::vector<VulkanDeviceExtensionDescription> extensions = { };
        DeviceFeatures supportedFeatures = DeviceFeatures::None;

        QueueOperations operations = QueueOperations::None;
        std::vector<VulkanQueueFamilyDescription> queueFamilyDescriptions = { };

        VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
        mutable u32 referenceCount = 0;
    };

    /* --- CONVERSIONS --- */
    SIERRA_API InstanceResult VkResultToInstanceResult(VkResult result);

    class SIERRA_API VulkanInstance final : public RenderingInstance, public VulkanResource
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit VulkanInstance(const RenderingInstanceCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        InstanceResult CreateDevice(const DeviceCreateInfo& createInfo, std::unique_ptr<Device>& outDevice) const override;

        /* --- SETTER METHODS --- */
        bool SetResourceName(VkDevice device, VkPointerHandle resource, VkObjectType type, std::string_view name) const;
        bool SetResourceName(VkDevice device, VkNumericHandle resource, VkObjectType type, std::string_view name) const;

        /* --- GETTER METHODS --- */
        [[nodiscard]] Version GetBackendVersion() const override { return vulkanVersion; }

        [[nodiscard]] VkInstance GetVulkanInstance() const { return instance; }
        [[nodiscard]] const VulkanInstanceFunctionTable& GetFunctionTable() const { return functionTable; }
        [[nodiscard]] std::span<const VulkanDeviceDescription> GetDeviceDescriptions() const { return deviceDescriptions; }

        /* --- DESTRUCTOR --- */
        ~VulkanInstance() override;

    private:
        friend class VulkanDevice;

        Version vulkanVersion = { 1, 0, 0 };
        VkInstance instance = VK_NULL_HANDLE;
        VulkanInstanceFunctionTable functionTable = { };
        VkDebugUtilsMessengerEXT debugMessenger = VK_NULL_HANDLE;

        std::vector<VulkanDeviceDescription> deviceDescriptions = { };
        InstanceResult CreateResourceTable(const VulkanDevice& device, VulkanResourceTable& outResourceTable) const;

    };

}
