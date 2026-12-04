//
// Created by Nikolay Kanchevski on 11.19.26.
//

#include "TriangleRenderer.h"

#include "../Tasks/TriangleRenderTask.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    TriangleRenderer::TriangleRenderer(const TriangleRendererCreateInfo& createInfo)
        : RenderGraphRenderer({
            .name = "Triangle Renderer",
            .device = createInfo.device,
            .tasks = {{
                std::make_shared<TriangleRenderTask>(TriangleRenderTaskCreateInfo { .vertexShader = createInfo.vertexShader, .fragmentShader = createInfo.fragmentShader })
            }}
        })
    {

    }

}
