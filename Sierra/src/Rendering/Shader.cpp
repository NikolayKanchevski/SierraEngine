//
// Created by Nikolay Kanchevski on 27.12.23.
//

#include "Shader.h"

#include "Device.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    DeviceResult Device::CreateShader(const ShaderCreateInfo& createInfo, std::unique_ptr<Shader>&) const
    {
        if (createInfo.shaderType == ShaderType::Undefined || createInfo.code.empty())
        {
            SR_ERROR("Cannot create shader [{0}], as its type must not be [ShaderType::Undefined] and its code must not be empty", createInfo.name);
            return DeviceResult::InvalidCreateInfo;
        }

        return DeviceResult::Success;
    }

}
