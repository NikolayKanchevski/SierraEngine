//
// Created by Nikolay Kanchevski on 19.11.24.
//

#include "YAMLMaterialSerializer.h"

#include <Sierra/src/Memory/WriteStream.h>
#include <Sierra/src/Utilities/RNG.h>

#include "../../Formats/YAML.h"

namespace SierraEngine
{

    namespace
    {
        // Node + members + albedo children + specular children + normal children
        constexpr size SETTINGS_NODE_COUNT = 1 + 5 + 3 + 2;

        // Albedo tint + albedo texture + specular shininess + specular texture + normal texture
        constexpr size SETTINGS_ARENA_SIZE =  15 + 20 + 6 + 20 + 20;

        std::string_view MaterialAlphaModeToString(const AlphaMode alphaMode)
        {
            switch (alphaMode)
            {
                case AlphaMode::Opaque:         return "Opaque";
                case AlphaMode::Transparent:    return "Transparent";
                default:                        break;
            }

            return "Undefined";
        }

        std::string_view MaterialCullModeToString(const CullMode cullMode)
        {
            switch (cullMode)
            {
                case CullMode::SingleSided:     return "SingleSided";
                case CullMode::DoubleSided:     return "DoubleSided";
                default:                                break;
            }

            return "Undefined";
        }

        void SerializeSettings(ryml::NodeRef rootNode, const MaterialSettings& settings)
        {
            ryml::NodeRef settingsNode = rootNode["settings"];
            settingsNode.set_map();

            ryml::NodeRef albedoNode = settingsNode["albedo"];
            albedoNode.set_map();
            {
                YAML::SerializeVector(albedoNode["tint"], glm::clamp(settings.albedo.tint, 0.0f, 1.0f)); // Cost: ~15 chars
                if (settings.albedo.texture.has_value()) YAML::SerializeNumeric(albedoNode["texture"], settings.albedo.texture->GetValue()); // Cost: ~20 chars
            }

            ryml::NodeRef specularNode = settingsNode["specular"];
            specularNode.set_map();
            {
                YAML::SerializeNumeric(specularNode["shininess"], glm::clamp(settings.specular.shininess, 0.0f, 512.0f)); // Cost: ~6 chars
                if (settings.specular.texture.has_value()) YAML::SerializeNumeric(specularNode["texture"], settings.specular.texture->GetValue()); // Cost: ~20 chars
            }

            ryml::NodeRef normalNode = settingsNode["normal"];
            normalNode.set_map();
            {
                if (settings.normal.texture.has_value()) YAML::SerializeNumeric(normalNode["texture"], settings.normal.texture->GetValue()); // Cost: ~20 chars
            }

            YAML::SerializeEnum(settingsNode["alphaMode"], settings.alphaMode, MaterialAlphaModeToString);
            YAML::SerializeEnum(settingsNode["cullMode"], settings.cullMode, MaterialCullModeToString);
        }
    }

    /* --- POLLING METHODS --- */

    std::optional<SerializedMaterial> YAMLMaterialSerializer::Serialize(const MaterialSerializeInfo& serializeInfo, MaterialID& outID) const
    {
        const size nodeCount = MANDATORY_NODE_COUNT + GetMetadataNodeCount(serializeInfo.metadata) + SETTINGS_NODE_COUNT;
        const size arenaSize = GetMetadataArenaSize(serializeInfo.metadata) + SETTINGS_ARENA_SIZE;

        ryml::Tree tree(nodeCount, arenaSize);
        outID = MaterialID(Sierra::RNG().Random<AssetID>());

        ryml::NodeRef rootNode = tree.rootref();
        rootNode.set_map();

        SerializeID(rootNode, outID.GetValue());
        SerializeMetadata(rootNode, serializeInfo.metadata);
        SerializeSettings(rootNode, serializeInfo.settings);

        const std::vector<char> data = ryml::emitrs_yaml<std::vector<char>>(tree);
        if (data.empty())
        {
            APP_WARNING("Could not YAML serialize material!");
            return std::nullopt;
        }

        constexpr size blobMemorySize = sizeof(AssetHeader);
        Sierra::WriteStream blob(blobMemorySize);

        if (const Sierra::StreamResult result = SerializeHeader(blob); result != Sierra::StreamResult::Success)
        {
            APP_WARNING("Could not write YAML serialize material, as writing asset header to stream failed");
            return std::nullopt;
        }

        SerializedMaterial material
        {
            .data = { reinterpret_cast<const uint8*>(data.data()), reinterpret_cast<const uint8*>(data.data()) + data.size() },
            .blob = blob.Release()
        };

        return material;
    }

}