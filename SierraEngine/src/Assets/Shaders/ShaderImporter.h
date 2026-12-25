//
// Created by Nikolay Kanchevski on 18.11.26.
//

#pragma once

#include <Sierra/src/Memory/WriteStream.h>

#include "../AssetImporter.h"

#include "ShaderSerializer.h"

namespace SierraEngine
{

    struct ShaderImportInfo
    {
        Sierra::RenderingBackendType backendType = Sierra::RenderingBackendType::Undefined;
    };

    struct ShaderEntryPointProperties
    {
        std::string name = { };
        Sierra::ShaderType type = Sierra::ShaderType::Undefined;
        u32x3 workGroupSize = { 1, 1, 1 };

        size codeOffset = 0;
        size codeMemorySize = 0;
    };

    struct ShaderProperties
    {
        std::vector<ShaderEntryPointProperties> entryPoints = { };
    };

    struct ImportedShader
    {
        ShaderID ID = { };
        AssetHeader header = { };
        AssetMetadata metadata = { };

        ShaderProperties properties = { };
        Sierra::RenderingBackendType backendType = Sierra::RenderingBackendType::Undefined;
        std::vector<u8> buffer = { };
    };

    class SIERRA_ENGINE_API ShaderImporter : public virtual AssetImporter
    {
    public:
        /* --- CONSTANTS --- */
        constexpr static AssetTypeSignature TYPE_SIGNATURE = { 'S', 'H' };

        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual std::optional<ShaderID> ImportID() const = 0;
        [[nodiscard]] virtual std::optional<AssetMetadata> ImportMetadata() const = 0;
        [[nodiscard]] virtual std::optional<ImportedShader> Import(Sierra::Stream& blob, const ShaderImportInfo& importInfo) const = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] AssetTypeSignature GetTypeSignature() const override { return TYPE_SIGNATURE; }

    protected:
        /* --- CONSTRUCTORS --- */
        ShaderImporter() = default;

        /* --- POLLING METHODS --- */
        Sierra::StreamResult ImportBlobAndProperties(Sierra::Stream& blob, std::span<const ShaderEntryPoint> entryPoints, Sierra::RenderingBackendType backendType, ShaderProperties& outProperties, Sierra::WriteStream& outBuffer) const;

    };

}
