//
// Created by Nikolay Kanchevski on 09.09.23.
//

#pragma once

#include "../RenderingInstance.h"
#include "VulkanResource.h"

#include "VulkanInstanceFunctionTable.h"

namespace Sierra
{

    class SIERRA_API VulkanInstance final : public RenderingInstance, public VulkanResource
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit VulkanInstance(const RenderingInstanceCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::unique_ptr<Device> CreateDevice(const DeviceCreateInfo& createInfo) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] Version GetBackendVersion() const override { return vulkanVersion; }

        [[nodiscard]] VkInstance GetVulkanInstance() const { return instance; }
        [[nodiscard]] const VulkanInstanceFunctionTable& GetFunctionTable() const { return functionTable; }
        [[nodiscard]] bool IsExtensionLoaded(const std::string_view extensionName) const { return std::ranges::find(loadedExtensions, std::hash<std::string_view>{}(extensionName.data())) != loadedExtensions.end(); }

        /* --- DESTRUCTOR --- */
        ~VulkanInstance() override;

    private:
        Version vulkanVersion = Version({ 1, 0, 0 });

        VkInstance instance = VK_NULL_HANDLE;
        std::vector<size> loadedExtensions = { };
        VulkanInstanceFunctionTable functionTable = { };

        #if SR_ENABLE_LOGGING
            VkDebugUtilsMessengerEXT debugMessenger = VK_NULL_HANDLE;
        #endif

    };

}
