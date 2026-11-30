//
// Created by Nikolay Kanchevski on 11.19.26.
//

#pragma once

#include "DrawFrame.h"
#include "../Scene/Scene.h"
#include "../Scene/SceneResources.h"
#include "../Scene/Components/Camera.h"
#include "../Scene/Components/Transform.h"

namespace SierraEngine
{

    using RenderTargetID = Sierra::Handle<uint32>;
    struct RenderTargetCreateInfo
    {
        Sierra::Dimensions2D dimensions = { };
    };

    enum class RenderDebugView : uint8
    {
        None,
        Albedo,
        Normal,
        Depth,
        Position
    };

    struct RenderInfo
    {
        RenderTargetID renderTarget = { };
        RenderDebugView debugView = RenderDebugView::None;

        const Scene& scene;
        SceneResources& sceneResources;
        const Camera& camera;
        const Transform& eye;
    };

    class SIERRA_ENGINE_API Renderer
    {
    public:
        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual bool CreateRenderTarget(const DrawFrame& drawFrame, const RenderTargetCreateInfo& createInfo, RenderTargetID& outID) = 0;
        virtual bool DestroyRenderTarget(const DrawFrame& drawFrame, RenderTargetID ID) = 0;

        virtual void Render(const DrawFrame& drawFrame, const RenderInfo& renderInfo) = 0;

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
