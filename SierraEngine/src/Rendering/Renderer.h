//
// Created by Nikolay Kanchevski on 11.19.26.
//

#pragma once

#include "DrawFrame.h"

namespace SierraEngine
{

    struct RenderTargetID : Sierra::Handle<uint32> { };

    class SIERRA_ENGINE_API Renderer
    {
    public:
        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual bool CreateRenderTarget(const DrawFrame& drawFrame, Sierra::Dimensions2D dimensions, RenderTargetID& outID) = 0;
        virtual bool DestroyRenderTarget(const DrawFrame& drawFrame, RenderTargetID ID) = 0;

        virtual void Render(const DrawFrame& drawFrame, RenderTargetID renderTarget) = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual const Sierra::Image* GetRenderTargetOutput(RenderTargetID ID) const noexcept = 0;

        /* --- COPY SEMANTICS --- */
        Renderer(const Renderer&) = delete;
        Renderer& operator=(const Renderer&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~Renderer() noexcept = default;

    protected:
        /* --- CONSTRUCTORS --- */
        explicit Renderer() = default;

        /* --- MOVE SEMANTICS --- */
        Renderer(Renderer&&) noexcept = default;
        Renderer& operator=(Renderer&&) noexcept = default;

    };

}
