//
// Created by Nikolay Kanchevski on 11.19.26.
//

#pragma once

#include "CommandFrame.h"

namespace SierraEngine
{

    using RenderTargetID = Sierra::Handle<uint32, struct RenderTargetIDTag>;

    class SIERRA_ENGINE_API Renderer
    {
    public:
        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual bool CreateRenderTarget(const CommandFrame& commandFrame, Sierra::Dimensions2D dimensions, RenderTargetID& outID) = 0;
        virtual bool DestroyRenderTarget(const CommandFrame& commandFrame, RenderTargetID ID) = 0;

        virtual void Render(const CommandFrame& commandFrame, RenderTargetID renderTarget) = 0;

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
