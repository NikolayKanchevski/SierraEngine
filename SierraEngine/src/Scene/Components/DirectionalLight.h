//
// Created by Nikolay Kanchevski on 25.11.26.
//

#pragma once

#include <Sierra/src/Core/Base.h>

#include "../Component.h"

namespace SierraEngine
{

    class SIERRA_ENGINE_API DirectionalLight final : public Component
    {
    public:
        /* --- CONSTRUCTORS --- */
        DirectionalLight() noexcept = default;

        /* --- SETTER METHODS --- */
        void SetColor(f32x3 color) noexcept;
        void SetIntensity(f32 intensity) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] f32x3 GetColor() const noexcept { return color; }
        [[nodiscard]] f32 GetIntensity() const noexcept { return intensity; }

        /* --- TYPE DATA --- */
        [[nodiscard]] constexpr static std::string_view GetName() { return "Directional Light"; }

        /* --- COPY SEMANTICS --- */
        DirectionalLight(const DirectionalLight&) = delete;
        DirectionalLight& operator=(const DirectionalLight&) = delete;

        /* --- MOVE SEMANTICS --- */
        DirectionalLight(DirectionalLight&&) noexcept = default;
        DirectionalLight& operator=(DirectionalLight&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~DirectionalLight() noexcept = default;

    private:
        f32x3 color = { 1.0f, 1.0f, 1.0f };
        f32 intensity = 1.0f;

    };

}