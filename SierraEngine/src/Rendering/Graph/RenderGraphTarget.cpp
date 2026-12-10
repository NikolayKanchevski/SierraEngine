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

        framebuffers.clear();
        images.clear();
        imageUsages.clear();
    }

    /* --- GETTER METHODS --- */

    const Sierra::Image& RenderGraphTarget::GetImage(const RenderGraphImage image) const
    {
        return *images[image.GetValue()];
    }

}
