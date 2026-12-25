//
// Created by Nikolay Kanchevski on 25.12.26.
//

#pragma once

#include "../Component.h"
#include "../../Assets/AssetID.h"
#include "../../Rendering/Objects/ArenaAllocator.h"
#include "../../Rendering/Primitives/PrimitiveGenerator.h"

namespace SierraEngine
{

    enum class ShapeType : u8
    {
        Cube,
        Plane,
        Sphere,
        Cylinder,
        Torus
    };

    using ShapeSettings = std::variant<CubeGenerateInfo, PlaneGenerateInfo, SphereGenerateInfo, CylinderGenerateInfo, TorusGenerateInfo>;

    struct ShapeRenderer final : Component
    {
        std::optional<MaterialID> material = std::nullopt;

        /* --- SETTER METHODS --- */
        void SetType(ShapeType type, ArenaAllocator& arenaAllocator);
        void SetSettings(const ShapeSettings& settings, ArenaAllocator& arenaAllocator);

        /* --- GETTER METHODS --- */
        [[nodiscard]] const MeshView& GetMesh() const { return mesh; }
        [[nodiscard]] const MeshBounds& GetBounds() const { return bounds; }

        [[nodiscard]] const ShapeSettings& GetSettings() const { return settings; }
        [[nodiscard]] ShapeType GetType() const;

    private:
        MeshView mesh = { };
        MeshBounds bounds = { };
        ShapeSettings settings = { };

    };

}
