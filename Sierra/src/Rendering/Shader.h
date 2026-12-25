//
// Created by Nikolay Kanchevski on 27.12.23.
//

#pragma once

#include "RenderingResource.h"

namespace Sierra
{

    enum class ShaderType : u8
    {
        Undefined,
        Vertex,
        Fragment,
        Compute
    };

    struct ShaderCreateInfo
    {
        std::string_view name = "Shader";
        ShaderType shaderType = ShaderType::Undefined;
        std::span<const u8> code = { };

        // Threads within each work group of a compute shader, as it declares them (Metal shaders do not carry it, so dispatches pass it instead)
        u32x3 workGroupSize = { 1, 1, 1 };
    };

    class SIERRA_API Shader : public virtual RenderingResource
    {
    protected:
        /* --- CONSTRUCTORS --- */
        Shader() = default;

    };

}
