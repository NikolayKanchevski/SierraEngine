//
// Created by Nikolay Kanchevski on 12.2.26.
//

#pragma once

#include <Sierra/src/Rendering/CommandBuffer.h>
#include <Sierra/src/Rendering/DestructionScheduler.h>

#include "../../Core/API.h"
#include "RenderGraphResources.h"

namespace SierraEngine
{

    class SIERRA_ENGINE_API RenderGraphTarget final
    {
    public:
        /* --- POLLING METHODS --- */
        void Destroy(Sierra::DestructionScheduler& destructionScheduler);

        /* --- GETTER METHODS --- */
        [[nodiscard]] Sierra::Dimensions2D GetDimensions() const noexcept { return framebuffers.front()->GetDimensions(); }
        [[nodiscard]] const Sierra::Image& GetImage(RenderGraphImage image) const;

        /* --- COPY SEMANTICS --- */
        RenderGraphTarget(const RenderGraphTarget&) = delete;
        RenderGraphTarget& operator=(const RenderGraphTarget&) = delete;

        /* --- MOVE SEMANTICS --- */
        RenderGraphTarget(RenderGraphTarget&&) noexcept = default;
        RenderGraphTarget& operator=(RenderGraphTarget&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~RenderGraphTarget() noexcept = default;

    private:
        friend class RenderGraph;

        std::vector<std::unique_ptr<Sierra::Image>> images = { };
        std::vector<Sierra::ImageCommandUsage> imageUsages = { }; // Last usage of every image, which carries over to the next frame
        std::vector<std::unique_ptr<Sierra::Framebuffer>> framebuffers = { };

        RenderGraphTarget() = default;

    };

}
