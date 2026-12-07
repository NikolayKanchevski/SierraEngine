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
        explicit AutoShaderImporter(const SerializedAssetData& data, Sierra::Stream& blob) noexcept;

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<ShaderID> ImportID() const noexcept;
        [[nodiscard]] std::optional<AssetMetadata> ImportMetadata() const noexcept;
        [[nodiscard]] std::optional<ImportedShader> Import(const ShaderImportInfo& importInfo) const noexcept;

        /* --- COPY SEMANTICS --- */
        AutoShaderImporter(const AutoShaderImporter&) = delete;
        AutoShaderImporter& operator=(const AutoShaderImporter&) = delete;

        /* --- MOVE SEMANTICS --- */
        AutoShaderImporter(AutoShaderImporter&&) noexcept = default;
        AutoShaderImporter& operator=(AutoShaderImporter&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~AutoShaderImporter() noexcept = default;

    private:
        Sierra::Stream* blob;
        std::unique_ptr<ShaderImporter> strategy = nullptr;

    };

}
