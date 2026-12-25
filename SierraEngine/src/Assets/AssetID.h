//
// Created by Nikolay Kanchevski on 15.11.24.
//

#pragma once

#include <Sierra/src/Core/Base.h>

namespace SierraEngine
{

    /* --- TYPE DEFINITIONS --- */
    using AssetID = u64;

    enum class TextureID : AssetID { };
    enum class ShaderID : AssetID { };
    enum class MaterialID : AssetID { };
    enum class MeshID : AssetID { };
    enum class ModelID : AssetID { };
    enum class SceneID : AssetID { };

}