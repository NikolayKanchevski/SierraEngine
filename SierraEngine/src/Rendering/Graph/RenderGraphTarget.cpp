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
        APP_THROW_IF(!image.HasValue() || image.GetValue() >= images.size(), Sierra::InvalidValueError(SR_FORMAT("Cannot get render graph image [{0}] of render target, as it does not exist", image.GetValue())));
        return *images[image.GetValue()];
    }

}
