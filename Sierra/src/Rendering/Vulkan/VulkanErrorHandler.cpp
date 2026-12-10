//
// Created by Nikolay Kanchevski on 4.10.24.
//

#include "VulkanErrorHandler.h"

#include <vulkan/vk_enum_string_helper.h>

#include "../DeviceErrors.h"

namespace Sierra
{

    void HandleVulkanError(const VkResult result, const std::string_view message)
    {
        if (result >= 0) return;

        switch (result)
        {
            case VK_ERROR_OUT_OF_HOST_MEMORY:
            case VK_ERROR_OUT_OF_DEVICE_MEMORY:                 throw DeviceOutOfMemory(message);
            default:                                            break;
        }

        throw UnknownDeviceError(message);
    }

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

    DeviceResult ReportVulkanError(const VkResult result, const std::string_view message)
    {
        SR_ERROR("{0}: {1}", message, string_VkResult(result));
        return VkResultToDeviceResult(result);
    }

    CommandResult VkResultToCommandResult(const VkResult result)
    {
        switch (result)
        {
            case VK_SUCCESS:                        return CommandResult::Success;
            case VK_ERROR_OUT_OF_HOST_MEMORY:       return CommandResult::InsufficientHostMemory;
            case VK_ERROR_OUT_OF_DEVICE_MEMORY:     return CommandResult::InsufficientDeviceMemory;
            default:                                break;
        }

        return CommandResult::Unknown;
    }

    CommandResult ReportVulkanCommandError(const VkResult result, const std::string_view message)
    {
        SR_ERROR("{0}: {1}", message, string_VkResult(result));
        return VkResultToCommandResult(result);
    }

}