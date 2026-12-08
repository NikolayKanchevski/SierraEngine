//
// Created by Nikolay Kanchevski on 12.2.26.
//

#pragma once

#include "RenderGraph.h"
#include "RenderGraphLayout.h"
#include "RenderGraphResourceBlackboard.h"

namespace SierraEngine
{

    class SIERRA_ENGINE_API GraphicsTask
    {
    public:
        /* --- POLLING METHODS --- */
        virtual void Setup(RenderGraphLayout& layout, RenderGraphResourceBlackboard& blackboard) = 0;
        virtual void Build(const Sierra::Device& device, const RenderGraph& graph) = 0;

        /* --- COPY SEMANTICS --- */
        GraphicsTask(const GraphicsTask&) = delete;
        GraphicsTask& operator=(const GraphicsTask&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~GraphicsTask() noexcept = default;

    protected:
        /* --- CONSTANTS --- */
        constexpr static uint32 FULLSCREEN_TRIANGLE_VERTEX_COUNT = 3;

        /* --- CONSTRUCTORS --- */
        explicit GraphicsTask() = default;

        /* --- MOVE SEMANTICS --- */
        GraphicsTask(GraphicsTask&&) noexcept = default;
        GraphicsTask& operator=(GraphicsTask&&) noexcept = default;

    };

}
