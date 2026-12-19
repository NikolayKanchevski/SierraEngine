//
// Created by Nikolay Kanchevski on 21.11.23.
//

#pragma once

#if !defined(__OBJC__)
    namespace Sierra
    {
        using MTLDevice = void;
    }
#endif

#include "MetalResource.h"
#include "../RenderingInstance.h"

#include "../Device.h"

namespace Sierra
{

    class MetalDevice;
    class MetalResourceTable;

    struct MetalDeviceDescription
    {
        std::string name = { };
        Version driverVersion = { };

        DeviceType type = DeviceType::Unknown;
        DeviceLimits limits = { };
        u64 deviceLocalMemorySize = 0;

        bool supportsRequiredFeatures = false;
        DeviceFeatures supportedFeatures = DeviceFeatures::None;
        QueueOperations operations = QueueOperations::All;

        id<MTLDevice> device = nil;
        mutable u32 referenceCount = 0;
    };

    class SIERRA_API MetalInstance final : public RenderingInstance, public MetalResource
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit MetalInstance(const RenderingInstanceCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        InstanceResult CreateDevice(const DeviceCreateInfo& createInfo, std::unique_ptr<Device>& outDevice) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] Version GetBackendVersion() const override { return metalVersion; }
        [[nodiscard]] std::span<const MetalDeviceDescription> GetDeviceDescriptions() const { return deviceDescriptions; }

        /* --- DESTRUCTOR --- */
        ~MetalInstance() override;

    private:
        friend class MetalDevice;

        Version metalVersion = { 0, 0, 0 };
        std::vector<MetalDeviceDescription> deviceDescriptions = { };

        InstanceResult CreateResourceTable(const MetalDevice& device, MetalResourceTable& outResourceTable) const;

    };

}
