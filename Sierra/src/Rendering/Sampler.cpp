//
// Created by Nikolay Kanchevski on 27.01.24.
//

#include "Sampler.h"

#include "Device.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    DeviceResult Device::CreateSampler(const SamplerCreateInfo& createInfo, std::unique_ptr<Sampler>&) const
    {
        if (!IsSamplerAnisotropySupported(createInfo.anisotropy))
        {
            SR_ERROR("Cannot create sampler [{0}], as device [{1}] does not support its anisotropy", createInfo.name, GetName());
            return DeviceResult::UnsupportedFeature;
        }

        return DeviceResult::Success;
    }

}