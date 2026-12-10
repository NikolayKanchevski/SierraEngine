//
// Created by Nikolay Kanchevski on 4.10.24.
//

#pragma once

#include "vulkan.h"
#include "../Device.h"
#include "../CommandBuffer.h"

namespace Sierra
{
    SIERRA_API void HandleVulkanError(VkResult result, std::string_view message);
    [[nodiscard]] SIERRA_API DeviceResult VkResultToDeviceResult(VkResult result);

    // Log failed call with its result, and return matching device result
    [[nodiscard]] SIERRA_API DeviceResult ReportVulkanError(VkResult result, std::string_view message);
    [[nodiscard]] SIERRA_API CommandResult VkResultToCommandResult(VkResult result);
    [[nodiscard]] SIERRA_API CommandResult ReportVulkanCommandError(VkResult result, std::string_view message);
}