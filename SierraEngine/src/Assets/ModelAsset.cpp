//
// Created by Nikolay Kanchevski on 12.4.26.
//

#include "ModelAsset.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    ModelAsset::ModelAsset(ModelAssetCreateInfo&& createInfo)
        : nodes(std::move(createInfo.properties.nodes)), meshes(std::move(createInfo.properties.meshes))
    {

    }

}
