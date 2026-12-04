//
// Created by Nikolay Kanchevski on 22.04.24.
//

#pragma once

#include "../Component.h"

#include "../../Rendering/Primitives/MeshView.h"

namespace SierraEngine
{

    class SIERRA_ENGINE_API MeshRenderer final : public Component
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit MeshRenderer(const MeshView& mesh) noexcept;

        /* --- SETTER METHODS --- */
        void SetAlbedoColor(ColorRGB albedoColor) noexcept;
        void SetSpecularStrength(float32 specularStrength) noexcept;
        void SetShininess(float32 shininess) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] const MeshView& GetMesh() const noexcept { return mesh; }

        [[nodiscard]] ColorRGB GetAlbedoColor() const noexcept { return albedoColor; }
        [[nodiscard]] float32 GetSpecularStrength() const noexcept { return specularStrength; }
        [[nodiscard]] float32 GetShininess() const noexcept { return shininess; }

        /* --- TYPE DATA --- */
        [[nodiscard]] constexpr static std::string_view GetName() { return "Mesh Renderer"; }

        /* --- COPY SEMANTICS --- */
        MeshRenderer(const MeshRenderer&) = delete;
        MeshRenderer& operator=(const MeshRenderer&) = delete;

        /* --- MOVE SEMANTICS --- */
        MeshRenderer(MeshRenderer&&) noexcept = default;
        MeshRenderer& operator=(MeshRenderer&&) noexcept = default;

        /* --- DESTRUCTORS --- */
        ~MeshRenderer() noexcept = default;

    private:
        MeshView mesh = { };

        ColorRGB albedoColor = { 1.0f, 1.0f, 1.0f };
        float32 specularStrength = 0.5f;
        float32 shininess = 32.0f;

    };

}