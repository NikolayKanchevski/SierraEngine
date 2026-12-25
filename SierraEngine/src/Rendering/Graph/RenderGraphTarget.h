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
        [[nodiscard]] Sierra::Dimensions2D GetDimensions() const { return dimensions; }
        [[nodiscard]] const Sierra::Image& GetImage(RenderGraphImage image) const;
        [[nodiscard]] const Sierra::Buffer& GetBuffer(RenderGraphBuffer buffer) const;

    private:
        friend class RenderGraph;
        friend class RenderGraphRenderer;

        Sierra::Dimensions2D dimensions = { };

        std::vector<std::unique_ptr<Sierra::Image>> images = { };
        std::vector<Sierra::ImageCommandUsage> imageUsages = { }; // Last usage of every image, which carries over to the next frame

        std::vector<std::unique_ptr<Sierra::Buffer>> buffers = { }; // Null until the graph first executes, which is when their memory size is known
        std::vector<Sierra::BufferCommandUsage> bufferUsages = { }; // Last usage of every buffer, which carries over to the next frame

        std::vector<std::unique_ptr<Sierra::Framebuffer>> framebuffers = { };

        RenderGraphTarget() = default;

    };

}
