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
        PointLight() = default;

        /* --- SETTER METHODS --- */
        void SetColor(f32x3 color);
        void SetIntensity(f32 intensity);
        void SetRadius(f32 radius);

        /* --- GETTER METHODS --- */
        [[nodiscard]] f32x3 GetColor() const { return color; }
        [[nodiscard]] f32 GetIntensity() const { return intensity; }
        [[nodiscard]] f32 GetRadius() const { return radius; }

        /* --- TYPE DATA --- */
        [[nodiscard]] constexpr static std::string_view GetName() { return "Point Light"; }

    private:
        f32x3 color = { 1.0f, 1.0f, 1.0f };
        f32 intensity = 1.0f;
        f32 radius = 10.0f;

    };

}