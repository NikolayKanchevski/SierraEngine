//
// Created by Nikolay Kanchevski on 25.11.26.
//

#pragma once

#include "../Component.h"

namespace SierraEngine
{

    class SIERRA_ENGINE_API DirectionalLight final : public Component
    {
    public:
        /* --- CONSTRUCTORS --- */
        DirectionalLight() noexcept = default;

        /* --- SETTER METHODS --- */
        void SetColor(ColorRGB color) noexcept;
        void SetIntensity(float32 intensity) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] ColorRGB GetColor() const noexcept { return color; }
        [[nodiscard]] float32 GetIntensity() const noexcept { return intensity; }

        /* --- TYPE DATA --- */
        [[nodiscard]] constexpr static std::string_view GetName() { return "Directional Light"; }

        /* --- COPY SEMANTICS --- */
        DirectionalLight(const DirectionalLight&) = delete;
        DirectionalLight& operator=(const DirectionalLight&) = delete;

        /* --- MOVE SEMANTICS --- */
        DirectionalLight(DirectionalLight&&) noexcept = default;
        DirectionalLight& operator=(DirectionalLight&&) noexcept = default;

        /* --- DESTRUCTORS --- */
        ~DirectionalLight() noexcept = default;

    private:
        ColorRGB color = { 1.0f, 1.0f, 1.0f };
        float32 intensity = 1.0f;

    };

}