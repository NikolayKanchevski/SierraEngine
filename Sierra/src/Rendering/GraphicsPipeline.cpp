//
// Created by Nikolay Kanchevski on 28.12.23.
//

#include "GraphicsPipeline.h"

#include "Device.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    u16 VertexInputToMemorySize(const VertexInput vertexInput)
    {
        switch (vertexInput)
        {
            case VertexInput::Int8:          return 1 * 1;
            case VertexInput::UInt8:         return 1 * 1;
            case VertexInput::Norm8:         return 1 * 1;
            case VertexInput::UNorm8:        return 1 * 1;
            case VertexInput::Int16:         return 1 * 2;
            case VertexInput::UInt16:        return 1 * 2;
            case VertexInput::Norm16:        return 1 * 2;
            case VertexInput::UNorm16:       return 1 * 2;
            case VertexInput::Float16:       return 1 * 2;
            case VertexInput::Int32:         return 1 * 4;
            case VertexInput::UInt32:        return 1 * 4;
            case VertexInput::Float32:       return 1 * 4;

            case VertexInput::Int8_2D:       return 2 * 1;
            case VertexInput::UInt8_2D:      return 2 * 1;
            case VertexInput::Norm8_2D:      return 2 * 1;
            case VertexInput::UNorm8_2D:     return 2 * 1;
            case VertexInput::Int16_2D:      return 2 * 2;
            case VertexInput::UInt16_2D:     return 2 * 2;
            case VertexInput::Norm16_2D:     return 2 * 2;
            case VertexInput::UNorm16_2D:    return 2 * 2;
            case VertexInput::Float16_2D:    return 2 * 2;
            case VertexInput::Int32_2D:      return 2 * 4;
            case VertexInput::UInt32_2D:     return 2 * 4;
            case VertexInput::Float32_2D:    return 2 * 4;

            case VertexInput::Int8_3D:       return  3 * 1;
            case VertexInput::UInt8_3D:      return  3 * 1;
            case VertexInput::Norm8_3D:      return  3 * 1;
            case VertexInput::UNorm8_3D:     return  3 * 1;
            case VertexInput::Int16_3D:      return  3 * 2;
            case VertexInput::UInt16_3D:     return  3 * 2;
            case VertexInput::Norm16_3D:     return  3 * 2;
            case VertexInput::UNorm16_3D:    return  3 * 2;
            case VertexInput::Float16_3D:    return  3 * 2;
            case VertexInput::Int32_3D:      return  3 * 4;
            case VertexInput::UInt32_3D:     return  3 * 4;
            case VertexInput::Float32_3D:    return  3 * 4;

            case VertexInput::Int8_4D:       return 4 * 1;
            case VertexInput::UInt8_4D:      return 4 * 1;
            case VertexInput::Norm8_4D:      return 4 * 1;
            case VertexInput::UNorm8_4D:     return 4 * 1;
            case VertexInput::Int16_4D:      return 4 * 2;
            case VertexInput::UInt16_4D:     return 4 * 2;
            case VertexInput::Norm16_4D:     return 4 * 2;
            case VertexInput::UNorm16_4D:    return 4 * 2;
            case VertexInput::Float16_4D:    return 4 * 2;
            case VertexInput::Int32_4D:      return 4 * 4;
            case VertexInput::UInt32_4D:     return 4 * 4;
            case VertexInput::Float32_4D:    return 4 * 4;
        }

        std::unreachable();
    }


    /* --- CONSTRUCTORS --- */

    DeviceResult Device::CreateGraphicsPipeline(const GraphicsPipelineCreateInfo& createInfo, std::unique_ptr<GraphicsPipeline>&) const
    {
        if (createInfo.pushConstantMemorySize % 4 != 0 || createInfo.pushConstantMemorySize > DeviceLimits::maxPushConstantSize)
        {
            SR_ERROR("Cannot create graphics pipeline [{0}], as its push constant size of [{1}] must be a multiple of [4] and at most [{2}]", createInfo.name, createInfo.pushConstantMemorySize, DeviceLimits::maxPushConstantSize);
            return DeviceResult::InvalidCreateInfo;
        }

        if (createInfo.subpassIndex >= createInfo.templateRenderPass.GetSubpassCount())
        {
            SR_ERROR("Cannot create graphics pipeline [{0}], as its subpass [{1}] does not exist in template render pass [{2}]", createInfo.name, createInfo.subpassIndex, createInfo.templateRenderPass.GetName());
            return DeviceResult::InvalidCreateInfo;
        }

        return DeviceResult::Success;
    }

}