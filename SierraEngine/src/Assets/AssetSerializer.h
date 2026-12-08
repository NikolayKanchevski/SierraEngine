//
// Created by Nikolay Kanchevski on 24.07.24.
//

#pragma once

#include <Sierra/src/Utilities/Stream.h>

#include "../Core/API.h"
#include "AssetID.h"
#include "AssetHeader.h"

namespace SierraEngine
{

    using SerializedAssetData = std::vector<u8>;
    using SerializedAssetBlob = std::vector<u8>;

    struct SerializedAsset
    {
        SerializedAssetData data = { };
        SerializedAssetBlob blob = { };
    };

    class SIERRA_ENGINE_API AssetSerializer
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual AssetSignature GetSignature() const;
        [[nodiscard]] virtual AssetVersion GetVersion() const = 0;

        [[nodiscard]] virtual AssetFormatSignature GetFormatSignature() const = 0;
        [[nodiscard]] virtual AssetTypeSignature GetTypeSignature() const = 0;

        /* --- COPY SEMANTICS --- */
        AssetSerializer(const AssetSerializer&) = delete;
        AssetSerializer& operator=(const AssetSerializer&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~AssetSerializer() = default;

    protected:
        /* --- CONSTRUCTORS --- */
        AssetSerializer() = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] Sierra::StreamResult SerializeHeader(Sierra::Stream& stream) const;

    };

}
