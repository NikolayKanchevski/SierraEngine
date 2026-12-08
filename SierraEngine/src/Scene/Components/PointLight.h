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
        void SetColor(f32x3 color) noexcept;
        void SetIntensity(f32 intensity) noexcept;
        void SetRadius(f32 radius) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] f32x3 GetColor() const noexcept { return color; }
        [[nodiscard]] f32 GetIntensity() const noexcept { return intensity; }
        [[nodiscard]] f32 GetRadius() const noexcept { return radius; }

        /* --- TYPE DATA --- */
        [[nodiscard]] constexpr static std::string_view GetName() { return "Point Light"; }

        /* --- COPY SEMANTICS --- */
        PointLight(const PointLight&) = delete;
        PointLight& operator=(const PointLight&) = delete;

        /* --- MOVE SEMANTICS --- */
        PointLight(PointLight&&) noexcept = default;
        PointLight& operator=(PointLight&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~PointLight() noexcept = default;

    private:
        f32x3 color = { 1.0f, 1.0f, 1.0f };
        f32 intensity = 1.0f;
        f32 radius = 10.0f;

    };

}