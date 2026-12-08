//
// Created by Nikolay Kanchevski on 22.09.26.
//

#pragma once

#include "../../Core/API.h"

#include "../../Rendering/Primitives/Mesh.h"

namespace SierraEngine
{

    struct MeshOptimizeInfo
    {
        std::span<const Vertex> vertices = { };
        std::span<const u32> indices = { };
    };

    class SIERRA_ENGINE_API MeshOptimizer
    {
    public:

        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual std::optional<Mesh> Optimize(const MeshOptimizeInfo& optimizeInfo) const = 0;

        /* --- COPY SEMANTICS --- */
        MeshOptimizer(const MeshOptimizer&) = delete;
        MeshOptimizer& operator=(const MeshOptimizer&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~MeshOptimizer() = default;

    protected:
        /* --- CONSTRUCTORS --- */
        MeshOptimizer() = default;

    };

}
