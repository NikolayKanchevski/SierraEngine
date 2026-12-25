//
// Created by Nikolay Kanchevski on 6.12.26.
//

#include "MeshAsset.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    MeshAsset::MeshAsset(const MeshAssetCreateInfo& createInfo)
        : mesh(createInfo.arenaAllocator.CreateMesh(createInfo.vertices, createInfo.indices)), bounds(createInfo.properties.bounds)
    {

    }

}
