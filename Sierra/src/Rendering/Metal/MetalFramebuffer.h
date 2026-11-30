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
        [[nodiscard]] Dimensions2D GetDimensions() const noexcept override {  return dimensions; }

        [[nodiscard]] std::span<const FramebufferAttachment> GetAttachments() const noexcept { return attachments; }

        /* --- COPY SEMANTICS --- */
        MetalFramebuffer(const MetalFramebuffer&) = delete;
        MetalFramebuffer& operator=(const MetalFramebuffer&) = delete;

        /* --- MOVE SEMANTICS --- */
        MetalFramebuffer(MetalFramebuffer&&) noexcept = default;
        MetalFramebuffer& operator=(MetalFramebuffer&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~MetalFramebuffer() noexcept override = default;

    private:
        Dimensions2D dimensions = { };
        std::vector<FramebufferAttachment> attachments = { };

    };

}