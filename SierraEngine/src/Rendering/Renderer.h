//
// Created by Nikolay Kanchevski on 19.11.26.
//

#pragma once

#include "CommandFrame.h"
#include "Graph/RenderGraphResources.h"

namespace SierraEngine
{

    using RenderTargetID = Sierra::Handle<u32, struct RenderTargetIDTag>;

    class SIERRA_ENGINE_API Renderer
    {
    public:
        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual RenderTargetID CreateRenderTarget(const CommandFrame& commandFrame, Sierra::Dimensions2D dimensions) = 0;
        virtual bool DestroyRenderTarget(const CommandFrame& commandFrame, RenderTargetID ID) = 0;

        virtual void Render(const CommandFrame& commandFrame, RenderTargetID renderTarget) = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual const Sierra::Image* GetRenderTargetOutput(RenderTargetID ID) const = 0;

        /* --- COPY SEMANTICS --- */
        Renderer(const Renderer&) = delete;
        Renderer& operator=(const Renderer&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~Renderer() = default;

    protected:
        /* --- CONSTRUCTORS --- */
        explicit Renderer() = default;

    };

}
