//
// Created by Nikolay Kanchevski on 12.2.26.
//

#include "RenderGraphTarget.h"

namespace SierraEngine
{

    /* --- POLLING METHODS --- */

    void RenderGraphTarget::Destroy(Sierra::DestructionScheduler& destructionScheduler)
    {
        // Queue resources, as previous frames may still be using them
        for (std::unique_ptr<Sierra::Framebuffer>& framebuffer : framebuffers) destructionScheduler.QueueResource(std::move(framebuffer));
        for (std::unique_ptr<Sierra::Image>& image : images) destructionScheduler.QueueResource(std::move(image));
        for (std::unique_ptr<Sierra::Buffer>& buffer : buffers)
        {
            if (buffer != nullptr) destructionScheduler.QueueResource(std::move(buffer));
        }

        framebuffers.clear();
        images.clear();
        imageUsages.clear();
        buffers.clear();
        bufferUsages.clear();
    }

    /* --- GETTER METHODS --- */

    const Sierra::Image& RenderGraphTarget::GetImage(const RenderGraphImage image) const
    {
        return *images[std::to_underlying(image)];
    }

    const Sierra::Buffer& RenderGraphTarget::GetBuffer(const RenderGraphBuffer buffer) const
    {
        return *buffers[std::to_underlying(buffer)];
    }

}
