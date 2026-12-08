//
// Created by Nikolay Kanchevski on 26.01.24.
//

#pragma once

#include "RenderingResource.h"

#include "Shader.h"

namespace Sierra
{

    struct ComputePipelineCreateInfo
    {
        std::string_view name = "Compute Pipeline";

        const Shader& computeShader;
        u16 pushConstantMemorySize = 0;
    };

    class SIERRA_API ComputePipeline : public virtual RenderingResource
    {
    protected:
        /* --- CONSTRUCTORS --- */
        explicit ComputePipeline(const ComputePipelineCreateInfo& createInfo);

    };

}
