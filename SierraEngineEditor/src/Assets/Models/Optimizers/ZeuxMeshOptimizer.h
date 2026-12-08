//
// Created by Nikolay Kanchevski on 22.09.26.
//

#pragma once

#include <SierraEngine/src/Assets/Meshes/MeshOptimizer.h>

namespace SierraEngine
{

    class ZeuxMeshOptimizer final : public MeshOptimizer
    {
    public:
        /* --- CONSTRUCTORS --- */
        ZeuxMeshOptimizer() = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<Mesh> Optimize(const MeshOptimizeInfo& optimizeInfo) const override;

    };

}
