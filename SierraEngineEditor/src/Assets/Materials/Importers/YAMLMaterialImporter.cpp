//
// Created by Nikolay Kanchevski on 22.11.24.
//

#include "YAMLMaterialImporter.h"

#include "../../Formats/YAML.h"

namespace SierraEngine
{

    namespace
    {
        AlphaMode StringToMaterialAlphaMode(const std::string_view string)
        {
             if (string == "Opaque")        return AlphaMode::Opaque;
             if (string == "Transparent")   return AlphaMode::Transparent;

            return AlphaMode::Opaque;
        }

        CullMode StringToMaterialCullMode(const std::string_view string)
        {
             if (string == "SingleSided")   return CullMode::SingleSided;
             if (string == "DoubleSided")   return CullMode::DoubleSided;

            return CullMode::SingleSided;
        }

        std::optional<MaterialSettings> ImportSettings(const ryml::ConstNodeRef rootNode)
        {
            const ryml::ConstNodeRef settingsNode = rootNode.find_child("settings");
            if (settingsNode.invalid()) return std::nullopt;

            MaterialSettings settings = { };

            if (const ryml::ConstNodeRef albedoNode = settingsNode.find_child("albedo"); !albedoNode.invalid())
            {
                settings.albedo.tint = YAML::ImportVector<ColorRGB<float32>>(albedoNode.find_child("tint")).value_or({ 1.0f, 1.0f, 1.0f });
                if (const ryml::ConstNodeRef texture = albedoNode.find_child("texture"); !texture.invalid())
                {
                    settings.albedo.texture = TextureID(YAML::ImportNumeric<AssetID>(texture).value_or(0));
                }
            }

            if (const ryml::ConstNodeRef specularNode = settingsNode.find_child("specular"); !specularNode.invalid())
            {
                settings.specular.shininess = glm::clamp(YAML::ImportNumeric<float32>(specularNode.find_child("shininess")).value_or(MaterialSpecular().shininess), 0.0f, 512.0f);
                if (const ryml::ConstNodeRef texture = specularNode.find_child("texture"); !texture.invalid())
                {
                    settings.specular.texture = TextureID(YAML::ImportNumeric<AssetID>(texture).value_or(0));
                }
            }

            if (const ryml::ConstNodeRef normalNode = settingsNode.find_child("normal"); !normalNode.invalid())
            {
                if (const ryml::ConstNodeRef texture = normalNode.find_child("texture"); !texture.invalid())
                {
                    settings.normal.texture = TextureID(YAML::ImportNumeric<AssetID>(texture).value_or(0));
                }
            }

            settings.alphaMode = YAML::ImportEnum(settingsNode.find_child("alphaMode"), StringToMaterialAlphaMode).value_or(AlphaMode::Opaque);
            settings.cullMode = YAML::ImportEnum(settingsNode.find_child("cullMode"), StringToMaterialCullMode).value_or(CullMode::SingleSided);

            return settings;
        }
    }

    /* --- CONSTRUCTORS --- */

    YAMLMaterialImporter::YAMLMaterialImporter(const SerializedAssetData& data) noexcept
        : tree(ryml::parse_in_arena(ryml::to_csubstr(std::string_view(reinterpret_cast<const char*>(data.data()), data.size())))), rootNode(tree.rootref())
    {

    }

    /* --- POLLING METHODS --- */

    std::optional<MaterialID> YAMLMaterialImporter::ImportID() const
    {
        const std::optional<AssetID> ID = YAMLImporter::ImportID(rootNode);
        if (!ID.has_value()) return std::nullopt;

        return MaterialID(*ID);
    }

    std::optional<AssetMetadata> YAMLMaterialImporter::ImportMetadata() const
    {
        return YAMLImporter::ImportMetadata(rootNode);
    }

    std::optional<ImportedMaterial> YAMLMaterialImporter::Import(Sierra::Stream& blob) const
    {
        AssetHeader header = { };
        if (blob.ReadAs<AssetHeader>(header) != Sierra::StreamResult::Success)
        {
            APP_WARNING("Cannot YAML import material, as its header could not be read");
            return std::nullopt;
        }

        if (header.signature.type != TYPE_SIGNATURE)
        {
            return std::nullopt;
        }

        if (header.signature.format != FORMAT_SIGNATURE)
        {
            APP_WARNING("Cannot YAML import material, as it was not serialized with YAML");
            return std::nullopt;
        }

        if (header.version > GetVersion())
        {
            APP_WARNING("Cannot YAML import material, as it was serialized with a newer version of YAML");
            return std::nullopt;
        }

        const std::optional<MaterialID> ID = ImportID();
        if (!ID.has_value())
        {
            APP_WARNING("Cannot YAML import material, as its ID is corrupted");
            return std::nullopt;
        }

        std::optional<AssetMetadata> metadata = ImportMetadata();
        if (!metadata.has_value())
        {
            APP_WARNING("Cannot YAML import material, as its metadata is corrupted");
            return std::nullopt;
        }

        std::optional<MaterialSettings> settings = ImportSettings(rootNode);
        if (!settings.has_value())
        {
            APP_WARNING("Cannot YAML import material, as its settings are corrupted");
            return std::nullopt;
        }

        ImportedMaterial material
        {
            .ID = MaterialID(ID->GetValue()),
            .header = std::move(header),
            .metadata = std::move(*metadata),
            .settings = std::move(*settings)
        };

        return material;
    }

}