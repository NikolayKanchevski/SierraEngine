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
        f32x4 floatingPoint = { 0.0f, 0.0f, 0.0f, 1.0f };
        u32x4 unsignedInteger;
        i32x4 signedInteger;
    };

    using ClearDepthValue = f32;

    struct ClearValue
    {
        ClearColorValue color = { };
        ClearDepthValue depth = 1.0f;
    };

    /* --- CONVERSIONS --- */
    [[nodiscard]] constexpr ClearValue ColorToClearValue(const f32 r, const f32 g = 0.0f, const f32 b = 0.0f, const f32 a = 1.0f) { return { .color = { .floatingPoint = { r, g, b, a } } }; }
    [[nodiscard]] constexpr ClearValue ColorToClearValue(const u32 r, const u32 g = 0, const u32 b = 0, const u32 a = 0) { return { .color = { .unsignedInteger = { r, g, b, a } } }; }
    [[nodiscard]] constexpr ClearValue ColorToClearValue(const i32 r, const i32 g = 0, const i32 b = 0, const i32 a = 0) { return { .color = { .signedInteger = { r, g, b, a } } }; }
    [[nodiscard]] constexpr ClearValue DepthToClearValue(const f32 value) { return { .depth = value }; }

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
        [[nodiscard]] virtual Dimensions2D GetDimensions() const = 0;
        [[nodiscard]] u32 GetWidth() const;
        [[nodiscard]] u32 GetHeight() const;

    protected:
        /* --- CONSTRUCTORS --- */
        Framebuffer() = default;

    };

}