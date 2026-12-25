//
// Created by Nikolay Kanchevski on 6.12.26.
//

#include "YAMLMeshImporter.h"

#include "../../Formats/YAML.h"
#include "SierraEngine/src/Rendering/Primitives/MeshBounds.h"

namespace SierraEngine
{

    namespace
    {
        [[nodiscard]] MeshCompression StringToMeshCompression(const std::string_view string)
        {
            if (string == "None") return MeshCompression::None;

            return MeshCompression::None;
        }

        [[nodiscard]] std::optional<MeshSettings> ImportSettings(const ryml::ConstNodeRef rootNode)
        {
            const ryml::ConstNodeRef settingsNode = rootNode.find_child("settings");
            if (settingsNode.invalid()) return std::nullopt;

            MeshSettings settings = { };

            return settings;
        }

        [[nodiscard]] std::optional<MeshProperties> ImportProperties(const ryml::ConstNodeRef rootNode, u32& outVertexCount, u32& outIndexCount)
        {
            const ryml::ConstNodeRef propertiesNode = rootNode.find_child("properties");
            if (propertiesNode.invalid()) return std::nullopt;

            MeshBounds bounds = { };
            const ryml::ConstNodeRef boundsNode = propertiesNode.find_child("bounds");
            if (!boundsNode.invalid())
            {
                bounds.center = YAML::ImportVector<f32x3>(boundsNode["center"]).value_or(f32x3(0.0f, 0.0f, 0.0f));
                bounds.radius = YAML::ImportNumeric<f32>(boundsNode["radius"]).value_or(0.0f);
                bounds.extents = YAML::ImportVector<f32x3>(boundsNode["extents"]).value_or(f32x3(0.0f, 0.0f, 0.0f));
            }

            outVertexCount = YAML::ImportNumeric<u32>(propertiesNode.find_child("vertexCount")).value_or(0);
            outIndexCount = YAML::ImportNumeric<u32>(propertiesNode.find_child("indexCount")).value_or(0);

            MeshProperties properties
            {
                .compression = YAML::ImportEnum(propertiesNode.find_child("compression"), StringToMeshCompression).value_or(MeshCompression::None),
                .bounds = std::move(bounds)
            };

            return properties;
        }
    }

    /* --- CONSTRUCTORS --- */

    YAMLMeshImporter::YAMLMeshImporter(const SerializedAssetData& data)
        : tree(ryml::parse_in_arena(ryml::to_csubstr(std::string_view(reinterpret_cast<const char*>(data.data()), data.size())))), rootNode(tree.rootref())
    {

    }

    /* --- POLLING METHODS --- */

    std::optional<MeshID> YAMLMeshImporter::ImportID() const
    {
        const std::optional<AssetID> ID = YAMLImporter::ImportID(rootNode);
        if (!ID.has_value()) return std::nullopt;

        return MeshID(*ID);
    }

    std::optional<AssetMetadata> YAMLMeshImporter::ImportMetadata() const
    {
        return YAMLImporter::ImportMetadata(rootNode);
    }

    std::optional<ImportedMesh> YAMLMeshImporter::Import(Sierra::Stream& blob) const
    {
        AssetHeader header = { };
        if (blob.ReadAs<AssetHeader>(header) != Sierra::StreamResult::Success)
        {
            APP_WARNING("Cannot YAML import mesh, as its header could not be read");
            return std::nullopt;
        }

        if (header.signature.type != TYPE_SIGNATURE)
        {
            APP_WARNING("Cannot YAML import mesh, as it is in fact not a texture");
            return std::nullopt;
        }

        if (header.signature.format != FORMAT_SIGNATURE)
        {
            APP_WARNING("Cannot YAML import mesh, as it was not serialized with YAML");
            return std::nullopt;
        }

        const std::optional<MeshID> ID = ImportID();
        if (!ID.has_value())
        {
            APP_WARNING("Cannot YAML import mesh, as its ID is corrupted");
            return std::nullopt;
        }

        std::optional<AssetMetadata> metadata = ImportMetadata();
        if (!metadata.has_value())
        {
            APP_WARNING("Cannot YAML import mesh, as its metadata is corrupted");
            return std::nullopt;
        }

        std::optional<MeshSettings> settings = ImportSettings(rootNode);
        if (!settings.has_value())
        {
            APP_WARNING("Cannot YAML import mesh [{0}], as its settings are corrupted", metadata->name);
            return std::nullopt;
        }

        u32 vertexCount, indexCount;
        std::optional<MeshProperties> properties = ImportProperties(rootNode, vertexCount, indexCount);
        if (!properties.has_value())
        {
            APP_WARNING("Cannot YAML import mesh [{0}], as its properties are corrupted", metadata->name);
            return std::nullopt;
        }

        std::vector<Vertex> vertices = { };
        std::vector<u32> indices = { };
        if (ImportBlob(blob, *properties, vertexCount, vertices, indexCount, indices) != Sierra::StreamResult::Success)
        {
            APP_WARNING("Could not YAML import mesh [{0}], as its blob is corrupted", metadata->name);
            return std::nullopt;
        }

        ImportedMesh mesh
        {
            .ID = *ID,
            .header = std::move(header),
            .metadata = std::move(*metadata),
            .settings = std::move(*settings),
            .properties = std::move(*properties),
            .vertices = std::move(vertices),
            .indices = std::move(indices)
        };

        return mesh;
    }

}
