//
// Created by Nikolay Kanchevski on 27.12.24.
//

#pragma once

#include "MetalResource.h"
#include "../Framebuffer.h"

#include "MetalDevice.h"

namespace Sierra
{

    class SIERRA_API MetalFramebuffer final : public Framebuffer, public MetalResource
    {
    public:
        /* --- CONSTRUCTORS --- */
        MetalFramebuffer(const MetalDevice& device, const FramebufferCreateInfo& createInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] Dimensions2D GetDimensions() const override {  return dimensions; }

        [[nodiscard]] std::span<const FramebufferAttachment> GetAttachments() const { return attachments; }

    private:
        Dimensions2D dimensions = { };
        std::vector<FramebufferAttachment> attachments = { };

    };

}