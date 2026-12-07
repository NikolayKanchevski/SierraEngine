//
// Created by Nikolay Kanchevski on 22.04.24.
//

#pragma once

#include "../Component.h"

#include "../../Assets/AssetID.h"

namespace SierraEngine
{

    class SIERRA_ENGINE_API MeshRenderer final : public Component
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit MeshRenderer(MeshID mesh) noexcept;

        /* --- SETTER METHODS --- */
        void SetMesh(MeshID mesh) noexcept;
        void SetMaterial(std::optional<MaterialID> material) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] MeshID GetMesh() const noexcept { return mesh; }
        [[nodiscard]] std::optional<MaterialID> GetMaterial() const noexcept { return material; }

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
        MeshID mesh = { };
        std::optional<MaterialID> material = std::nullopt;

    };

}
