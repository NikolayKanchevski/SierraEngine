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
    };

    class SIERRA_API Shader : public virtual RenderingResource
    {
    protected:
        /* --- CONSTRUCTORS --- */
        explicit Shader(const ShaderCreateInfo& createInfo);

    };

}
