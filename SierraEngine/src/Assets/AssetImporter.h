//
// Created by Nikolay Kanchevski on 30.10.24.
//

#pragma once

#include "../Core/API.h"

#include "AssetHeader.h"

namespace SierraEngine
{

    class SIERRA_ENGINE_API AssetImporter
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual AssetSignature GetSignature() const;
        [[nodiscard]] virtual AssetVersion GetVersion() const = 0;

        [[nodiscard]] virtual AssetFormatSignature GetFormatSignature() const = 0;
        [[nodiscard]] virtual AssetTypeSignature GetTypeSignature() const = 0;

        /* --- COPY SEMANTICS --- */
        AssetImporter(const AssetImporter&) = delete;
        AssetImporter& operator=(const AssetImporter&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~AssetImporter() = default;

    protected:
        /* --- CONSTRUCTORS --- */
        AssetImporter() = default;

    };

}