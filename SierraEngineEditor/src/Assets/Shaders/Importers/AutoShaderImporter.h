//
// Created by Nikolay Kanchevski on 18.11.26.
//

#pragma once

#include <SierraEngine/src/Assets/Shaders/ShaderImporter.h>

namespace SierraEngine
{

    class AutoShaderImporter final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit AutoShaderImporter(const SerializedAssetData& data, Sierra::Stream& blob);

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<ShaderID> ImportID() const;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const;
        [[nodiscard]] std::optional<ImportedShader> Import(const ShaderImportInfo& importInfo) const;

    private:
        Sierra::Stream* blob;
        std::unique_ptr<ShaderImporter> strategy = nullptr;

    };

}
