//
// Created by Nikolay Kanchevski on 05.07.24.
//

#pragma once

#include <Sierra/src/Core/Base.h>

#include "AssetID.h"
#include "../Core/API.h"

namespace SierraEngine
{

    enum class AssetType : u8
    {
        Unknown,
        Texture,
        Material,
        Mesh,
        Model,
        Scene,
        Shader
    };

    class SIERRA_ENGINE_API Asset
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual AssetType GetType() const = 0;

        /* --- COPY SEMANTICS --- */
        Asset(const Asset&) = delete;
        Asset& operator=(const Asset&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~Asset() = default;

    protected:
        /* --- CONSTRUCTORS --- */
        Asset() = default;

    };

}