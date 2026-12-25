//
// Created by Nikolay Kanchevski on 18.11.26.
//

#include "YAMLShaderImporter.h"

#include "../../Formats/YAML.h"

namespace SierraEngine
{

    namespace
    {
        [[nodiscard]] Sierra::ShaderType StringToShaderType(const std::string_view string)
        {
            if (string == "Vertex")     return Sierra::ShaderType::Vertex;
            if (string == "Fragment")   return Sierra::ShaderType::Fragment;
            if (string == "Compute")    return Sierra::ShaderType::Compute;

            return Sierra::ShaderType::Undefined;
        }

        [[nodiscard]] std::vector<ShaderEntryPoint> ImportEntryPoints(const ryml::ConstNodeRef rootNode)
        {
            const ryml::ConstNodeRef propertiesNode = rootNode.find_child("properties");
            if (propertiesNode.invalid()) return { };

            const ryml::ConstNodeRef entryPointsNode = propertiesNode.find_child("entryPoints");
            if (entryPointsNode.invalid() || !entryPointsNode.is_seq()) return { };

            std::vector<ShaderEntryPoint> entryPoints = { };
            entryPoints.reserve(entryPointsNode.num_children());

            // The code of every entry point is stored back to back, as [ SPIR-V | macOS Metal source | iOS Metal source ], in the order they are listed in
            size codeOffset = 0;
            for (const ryml::ConstNodeRef entryPointNode : entryPointsNode.children())
            {
                std::optional<std::string> name = YAML::ImportString(entryPointNode.find_child("name"));
                if (!name.has_value()) return { };

                const std::optional<Sierra::ShaderType> type = YAML::ImportEnum(entryPointNode.find_child("type"), StringToShaderType);
                if (!type.has_value() || *type == Sierra::ShaderType::Undefined) return { };

                // Only compute entry points have work groups, so others go without one
                u32x3 workGroupSize = { 1, 1, 1 };
                if (*type == Sierra::ShaderType::Compute)
                {
                    const std::optional<u32x3> importedWorkGroupSize = YAML::ImportVector<u32x3>(entryPointNode.find_child("workGroupSize"));
                    if (!importedWorkGroupSize.has_value()) return { };
                    workGroupSize = *importedWorkGroupSize;
                }

                const std::optional<u64> spirvMemorySize = YAML::ImportNumeric<u64>(entryPointNode.find_child("spirvMemorySize"));
                if (!spirvMemorySize.has_value()) return { };

                const std::optional<u64> macOSMetalSourceMemorySize = YAML::ImportNumeric<u64>(entryPointNode.find_child("macOSMetalSourceMemorySize"));
                if (!macOSMetalSourceMemorySize.has_value()) return { };

                const std::optional<u64> iOSMetalSourceMemorySize = YAML::ImportNumeric<u64>(entryPointNode.find_child("iOSMetalSourceMemorySize"));
                if (!iOSMetalSourceMemorySize.has_value()) return { };

                ShaderEntryPoint entryPoint
                {
                    .name = std::move(*name),
                    .type = *type,
                    .workGroupSize = workGroupSize,
                    .spirvCodeOffset = codeOffset,
                    .spirvCodeMemorySize = *spirvMemorySize,
                    .macOSMetalCodeOffset = codeOffset + *spirvMemorySize,
                    .macOSMetalCodeMemorySize = *macOSMetalSourceMemorySize,
                    .iOSMetalCodeOffset = codeOffset + *spirvMemorySize + *macOSMetalSourceMemorySize,
                    .iOSMetalCodeMemorySize = *iOSMetalSourceMemorySize
                };

                codeOffset += *spirvMemorySize + *macOSMetalSourceMemorySize + *iOSMetalSourceMemorySize;
                entryPoints.emplace_back(std::move(entryPoint));
            }

            return entryPoints;
        }
    }

    /* --- CONSTRUCTORS --- */

    YAMLShaderImporter::YAMLShaderImporter(const SerializedAssetData& data)
        : tree(ryml::parse_in_arena(ryml::to_csubstr(std::string_view(reinterpret_cast<const char*>(data.data()), data.size())))), rootNode(tree.rootref())
    {

    }

    /* --- POLLING METHODS --- */

    std::optional<ShaderID> YAMLShaderImporter::ImportID() const
    {
        const std::optional<AssetID> ID = YAMLImporter::ImportID(rootNode);
        if (!ID.has_value()) return std::nullopt;

        return ShaderID(*ID);
    }

    std::optional<AssetMetadata> YAMLShaderImporter::ImportMetadata() const
    {
        return YAMLImporter::ImportMetadata(rootNode);
    }

    std::optional<ImportedShader> YAMLShaderImporter::Import(Sierra::Stream& blob, const ShaderImportInfo& importInfo) const
    {
        if (importInfo.backendType == Sierra::RenderingBackendType::Undefined)
        {
            APP_WARNING("Cannot import shader, as specified backend type must not be [RenderingBackendType::Undefined]");
            return std::nullopt;
        }

        AssetHeader header = { };
        if (blob.ReadAs<AssetHeader>(header) != Sierra::StreamResult::Success)
        {
            APP_WARNING("Cannot YAML import shader, as its header could not be read");
            return std::nullopt;
        }

        if (header.signature.type != TYPE_SIGNATURE)
        {
            APP_WARNING("Cannot YAML import shader, as it is in fact not a texture");
            return std::nullopt;
        }

        if (header.signature.format != FORMAT_SIGNATURE)
        {
            APP_WARNING("Cannot YAML import shader, as it was not serialized with YAML");
            return std::nullopt;
        }

        if (header.version > GetVersion())
        {
            APP_WARNING("Cannot YAML import shader, as it was serialized with a newer version of YAML");
            return std::nullopt;
        }

        const std::optional<ShaderID> ID = ImportID();
        if (!ID.has_value())
        {
            APP_WARNING("Cannot YAML import shader, as its ID is corrupted");
            return std::nullopt;
        }

        std::optional<AssetMetadata> metadata = ImportMetadata();
        if (!metadata.has_value())
        {
            APP_WARNING("Cannot YAML import shader, as its metadata is corrupted");
            return std::nullopt;
        }

        const std::vector<ShaderEntryPoint> entryPoints = ImportEntryPoints(rootNode);
        if (entryPoints.empty())
        {
            APP_WARNING("Cannot YAML import shader [{0}], as its properties are corrupted", metadata->name);
            return std::nullopt;
        }

        Sierra::WriteStream buffer = { };
        ShaderProperties properties = { };
        if (ImportBlobAndProperties(blob, entryPoints, importInfo.backendType, properties, buffer) != Sierra::StreamResult::Success)
        {
            APP_WARNING("Cannot YAML import shader [{0}], as its blob is corrupted", metadata->name);
            return std::nullopt;
        }

        ImportedShader shader
        {
            .ID = ShaderID(std::to_underlying(*ID)),
            .header = std::move(header),
            .metadata = std::move(*metadata),
            .properties = std::move(properties),
            .backendType = importInfo.backendType,
            .buffer = buffer.Release()
        };

        return shader;
    }

}
