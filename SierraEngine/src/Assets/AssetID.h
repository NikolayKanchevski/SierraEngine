//
// Created by Nikolay Kanchevski on 15.11.24.
//

#pragma once

#include <Sierra/src/Core/Handle.hpp>

namespace SierraEngine
{

    /* --- TYPE DEFINITIONS --- */
    using AssetID = uint64;

    using TextureID = Sierra::Handle<AssetID, struct TextureIDTag>;
    using ShaderID = Sierra::Handle<AssetID, struct ShaderIDTag>;
    using MaterialID = Sierra::Handle<AssetID, struct MaterialIDTag>;
    using MeshID = Sierra::Handle<AssetID, struct MeshIDTag>;
    using ModelID = Sierra::Handle<AssetID, struct ModelIDTag>;
    using SceneID = Sierra::Handle<AssetID, struct SceneIDTag>;

}