//
// Created by Nikolay Kanchevski on 09.09.23.
//

#pragma once

#include "RenderingResource.h"
#include "../Core/Version.h"

#include "Device.h"

namespace Sierra
{

    struct RenderingInstanceCreateInfo
    {
        std::string_view name = "Rendering Context";
        std::string_view applicationName = "Sierra Application";
        Version applicationVersion = { 1, 0, 0 };
    };

    enum class [[nodiscard]] InstanceResult : u8
    {
        Unknown,
        Success,
        UnsupportedFeature
    };
    [[nodiscard]] SIERRA_API std::string_view InstanceResultToString(InstanceResult result);

    class SIERRA_API RenderingInstance : public virtual RenderingResource
    {
    public:
        /* --- POLLING METHODS --- */
        virtual InstanceResult CreateDevice(const DeviceCreateInfo& createInfo, std::unique_ptr<Device>& outDevice) const = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual Version GetBackendVersion() const = 0;

    protected:
        /* --- CONSTRUCTORS --- */
        explicit RenderingInstance(const RenderingInstanceCreateInfo& createInfo);

    };

}
