//
// Created by Nikolay Kanchevski on 12.2.26.
//

#pragma once

#include "RenderGraph.h"
#include "RenderGraphLayout.h"
#include "RenderGraphResourceBlackboard.h"

namespace SierraEngine
{

    class SIERRA_ENGINE_API RenderTask
    {
    public:
        /* --- POLLING METHODS --- */
        virtual void Setup(RenderGraphLayout& layout, RenderGraphResourceBlackboard& blackboard) = 0;
        virtual void Build(const Sierra::Device& device, const RenderGraph& graph) = 0;

        /* --- COPY SEMANTICS --- */
        RenderTask(const RenderTask&) = delete;
        RenderTask& operator=(const RenderTask&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~RenderTask() = default;

    protected:
        /* --- CONSTANTS --- */
        constexpr static u32 FULLSCREEN_TRIANGLE_VERTEX_COUNT = 3;

        /* --- CONSTRUCTORS --- */
        explicit RenderTask() = default;

    };

}
