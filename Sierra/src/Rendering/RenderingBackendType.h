//
// Created by Nikolay Kanchevski on 8.10.24.
//

#pragma once

#include "../Core/Base.h"

namespace Sierra
{

    enum class RenderingBackendType : u8
    {
        Undefined,
        Vulkan,
        DirectX,
        Metal,
        OpenGL,
        WebGPU,
        #if SR_METAL_SUPPORTED
            Best = Metal
        #elif SR_VULKAN_SUPPORTED
            Best = Vulkan
        #elif SR_DIRECTX_SUPPORTED
            Best = DirectX
        #elif SR_OPENGL_SUPPORTED
            Best = OpenGL
        #elif SR_WEBGPU_SUPPORTED
            Best = WebGPU
        #else
            #error "No rendering backends built!"
        #endif
    };

    /* --- CONVERSIONS --- */
    [[nodiscard]] std::string_view RenderingBackendTypeToString(RenderingBackendType type);

}