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

        if (createInfo.shaderType == ShaderType::Compute)
        {
            const u32x3 maxWorkGroupSize = GetLimits().maxWorkGroupSize;
            if (createInfo.workGroupSize.x == 0 || createInfo.workGroupSize.y == 0 || createInfo.workGroupSize.z == 0 || createInfo.workGroupSize.x > maxWorkGroupSize.x || createInfo.workGroupSize.y > maxWorkGroupSize.y || createInfo.workGroupSize.z > maxWorkGroupSize.z)
            {
                SR_ERROR("Cannot create compute shader [{0}], as its work group size of [{1}x{2}x{3}] must not be zero, nor exceed the device's maximum of [{4}x{5}x{6}]", createInfo.name, createInfo.workGroupSize.x, createInfo.workGroupSize.y, createInfo.workGroupSize.z, maxWorkGroupSize.x, maxWorkGroupSize.y, maxWorkGroupSize.z);
                return DeviceResult::InvalidCreateInfo;
            }
        }

        return DeviceResult::Success;
    }

}
