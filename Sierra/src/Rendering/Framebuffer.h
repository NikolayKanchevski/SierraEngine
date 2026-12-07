//
// Created by Nikolay Kanchevski on 13.11.24.
//

#pragma once

#include "RenderingResource.h"
#include "RenderPass.h"
#include "../Utilities/Dimensions.h"

namespace Sierra
{

    union ClearColorValue
    {
        ColorRGBA<float32> floatingPoint = { 0.0f, 0.0f, 0.0f, 1.0f };
        ColorRGBA<uint32> unsignedInteger;
        ColorRGBA<int32> signedInteger;
    };

    union ClearDepthValue
    {
        float32 value = 1.0f;
    };

    struct ClearValue
    {
        ClearColorValue color = { };
        ClearDepthValue depth = { };
    };

    /* --- CONVERSIONS --- */
    [[nodiscard]] constexpr ClearValue ColorToClearValue(const float32 r, const float32 g = 0.0f, const float32 b = 0.0f, const float32 a = 1.0f) noexcept { return { .color = { .floatingPoint = { r, g, b, a } } }; }
    [[nodiscard]] constexpr ClearValue ColorToClearValue(const uint32 r, const uint32 g = 0, const uint32 b = 0, const uint32 a = 0) noexcept { return { .color = { .unsignedInteger = { r, g, b, a } } }; }
    [[nodiscard]] constexpr ClearValue ColorToClearValue(const int32 r, const int32 g = 0, const int32 b = 0, const int32 a = 0) noexcept { return { .color = { .signedInteger = { r, g, b, a } } }; }
    [[nodiscard]] constexpr ClearValue DepthToClearValue(const float32 value) noexcept { return { .depth = { .value = value } }; }



    struct FramebufferAttachment
    {
        const Image& image;
        const Image* resolveImage = nullptr;
        ClearValue clearValue = { };
    };

    struct FramebufferCreateInfo
    {
        std::string_view name = "Framebuffer";
        Dimensions2D dimensions = { };

        const RenderPass& templateRenderPass;
        std::span<const FramebufferAttachment> attachments = { };
    };

    class SIERRA_API Framebuffer : public virtual RenderingResource
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual Dimensions2D GetDimensions() const noexcept = 0;
        [[nodiscard]] uint32 GetWidth() const noexcept;
        [[nodiscard]] uint32 GetHeight() const noexcept;

        /* --- COPY SEMANTICS --- */
        Framebuffer(const Framebuffer&) = delete;
        Framebuffer& operator=(const Framebuffer&) = delete;

        /* --- DESTRUCTOR --- */
        ~Framebuffer() noexcept override = default;

    protected:
        /* --- CONSTRUCTORS --- */
        explicit Framebuffer(const FramebufferCreateInfo& createInfo);

        /* --- MOVE SEMANTICS --- */
        Framebuffer(Framebuffer&&) noexcept = default;
        Framebuffer& operator=(Framebuffer&&) noexcept = default;

    };

}