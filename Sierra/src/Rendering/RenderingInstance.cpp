//
// Created by Nikolay Kanchevski on 3.10.24.
//

#include "RenderingInstance.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    std::string_view InstanceResultToString(const InstanceResult result)
    {
        switch (result)
        {
            case InstanceResult::Unknown:               return "Unknown";
            case InstanceResult::Success:               return "Success";
            case InstanceResult::UnsupportedFeature:    return "Unsupported Feature";
        }

        std::unreachable();
    }

    /* --- CONSTRUCTORS --- */

    RenderingInstance::RenderingInstance(const RenderingInstanceCreateInfo& createInfo)
    {
        SR_THROW_IF(createInfo.name.empty(), InvalidValueError("Cannot create rendering context, as specified name must not be empty"));
        SR_THROW_IF(createInfo.applicationName.empty(), InvalidValueError("Cannot create rendering context, as specified application name must not be empty"));
    }

    /* --- POLLING METHODS --- */

    InstanceResult RenderingInstance::CreateDevice(const DeviceCreateInfo&, std::unique_ptr<Device>&) const
    {
        return InstanceResult::Success;
    }

}