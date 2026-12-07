//
// Created by Nikolay Kanchevski on 25.11.26.
//

#pragma once

#include <Sierra/src/Core/Base.h>

#include "../Component.h"

namespace SierraEngine
{

    class SIERRA_ENGINE_API PointLight final : public Component
    {
    public:
        /* --- CONSTRUCTORS --- */
        PointLight() noexcept = default;

        /* --- SETTER METHODS --- */
        void SetColor(ColorRGB<float32> color) noexcept;
        void SetIntensity(float32 intensity) noexcept;
        void SetRadius(float32 radius) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] ColorRGB<float32> GetColor() const noexcept { return color; }
        [[nodiscard]] float32 GetIntensity() const noexcept { return intensity; }
        [[nodiscard]] float32 GetRadius() const noexcept { return radius; }

        /* --- TYPE DATA --- */
        [[nodiscard]] constexpr static std::string_view GetName() { return "Point Light"; }

        /* --- COPY SEMANTICS --- */
        PointLight(const PointLight&) = delete;
        PointLight& operator=(const PointLight&) = delete;

        /* --- MOVE SEMANTICS --- */
        PointLight(PointLight&&) noexcept = default;
        PointLight& operator=(PointLight&&) noexcept = default;

        /* --- DESTRUCTORS --- */
        ~PointLight() noexcept = default;

    private:
        ColorRGB<float32> color = { 1.0f, 1.0f, 1.0f };
        float32 intensity = 1.0f;
        float32 radius = 10.0f;

    };

}