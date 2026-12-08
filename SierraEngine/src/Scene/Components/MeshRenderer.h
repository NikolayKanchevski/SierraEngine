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
        explicit MeshRenderer(MeshID mesh);

        /* --- SETTER METHODS --- */
        void SetMesh(MeshID mesh);
        void SetMaterial(std::optional<MaterialID> material);

        /* --- GETTER METHODS --- */
        [[nodiscard]] MeshID GetMesh() const { return mesh; }
        [[nodiscard]] std::optional<MaterialID> GetMaterial() const { return material; }

        /* --- TYPE DATA --- */
        [[nodiscard]] constexpr static std::string_view GetName() { return "Mesh Renderer"; }

    private:
        MeshID mesh = { };
        std::optional<MaterialID> material = std::nullopt;

    };

}
