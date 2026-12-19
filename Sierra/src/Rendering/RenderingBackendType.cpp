//
// Created by Nikolay Kanchevski on 18.12.26.
//

#include "RenderingBackendType.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    std::string_view RenderingBackendTypeToString(const RenderingBackendType type)
    {
        switch (type)
        {
            case RenderingBackendType::Undefined:   return "Undefined";
            case RenderingBackendType::Vulkan:      return "Vulkan";
            case RenderingBackendType::DirectX:     return "DirectX";
            case RenderingBackendType::Metal:       return "Metal";
            case RenderingBackendType::OpenGL:      return "OpenGL";
            case RenderingBackendType::WebGPU:      return "WebGPU";
        }

        std::unreachable();
    }


}