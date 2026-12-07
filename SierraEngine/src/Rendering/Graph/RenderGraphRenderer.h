//
// Created by Nikolay Kanchevski on 12.2.26.
//

#pragma once

#include "../Renderer.h"
#include "RenderGraph.h"
#include "GraphicsTask.h"

namespace SierraEngine
{

    struct GraphRendererCreateInfo
    {
        std::string_view name = "Graph Renderer";
        const Sierra::Device& device;
        std::span<const std::shared_ptr<GraphicsTask>> tasks = { };
    };

    class SIERRA_ENGINE_API RenderGraphRenderer : public Renderer
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit RenderGraphRenderer(const GraphRendererCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        [[nodiscard]] bool CreateRenderTarget(const CommandFrame& commandFrame, Sierra::Dimensions2D dimensions, RenderTargetID& outID) override;
        bool DestroyRenderTarget(const CommandFrame& commandFrame, RenderTargetID ID) override;

        void Render(const CommandFrame& commandFrame, RenderTargetID renderTarget) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] const Sierra::Image* GetRenderTargetOutput(RenderTargetID ID) const noexcept override;

        [[nodiscard]] const RenderGraph& GetGraph() const noexcept { return *graph; }
        [[nodiscard]] const RenderGraphResourceBlackboard& GetBlackboard() const noexcept { return blackboard; }

        /* --- COPY SEMANTICS --- */
        RenderGraphRenderer(const RenderGraphRenderer&) = delete;
        RenderGraphRenderer& operator=(const RenderGraphRenderer&) = delete;

        /* --- MOVE SEMANTICS --- */
        RenderGraphRenderer(RenderGraphRenderer&&) noexcept = default;
        RenderGraphRenderer& operator=(RenderGraphRenderer&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~RenderGraphRenderer() noexcept override = default;

    protected:
        /* --- GETTER METHODS --- */
        [[nodiscard]] const std::string& GetName() const noexcept { return name; }
        [[nodiscard]] RenderGraphTarget* GetRenderTarget(const RenderTargetID ID) noexcept { return renderTargets.GetItem(ID); }
        [[nodiscard]] const RenderGraphTarget* GetRenderTarget(const RenderTargetID ID) const noexcept { return renderTargets.GetItem(ID); }

    private:
        std::string name;

        RenderGraphResourceBlackboard blackboard = { };
        std::vector<std::shared_ptr<GraphicsTask>> tasks = { };

        std::optional<RenderGraph> graph = std::nullopt;
        Sierra::HandleManager<RenderTargetID, RenderGraphTarget> renderTargets = { };

    };

}
