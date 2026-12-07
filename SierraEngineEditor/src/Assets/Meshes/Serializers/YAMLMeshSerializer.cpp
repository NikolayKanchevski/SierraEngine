//
// Created by Nikolay Kanchevski on 6.12.26.
//

#include "YAMLMeshSerializer.h"

#include <Sierra/src/Memory/WriteStream.h>
#include <Sierra/src/Utilities/RNG.h>

#include "../../Formats/YAML.h"

namespace SierraEngine
{

    namespace
    {
        constexpr size SETTINGS_NODE_COUNT = 1; // Node
        constexpr size SETTINGS_ARENA_SIZE = 0;

        constexpr size PROPERTIES_NODE_COUNT = 1 + 3; // Node + vertex count + index count + compression
        constexpr size PROPERTIES_ARENA_SIZE = 10 + 10 + 4; // Vertex count + index count + compression

        [[nodiscard]] std::string_view MeshCompressionToString(const MeshCompression compression) noexcept
        {
            switch (compression)
            {
                case MeshCompression::None:     return "None";
            }

            return "Unknown";
        }

        void SerializeSettings(ryml::NodeRef rootNode, const MeshSettings&)
        {
            ryml::NodeRef settingsNode = rootNode["settings"];
            settingsNode.set_map(ryml::FLOW_SPC);
        }

        void SerializeProperties(ryml::NodeRef rootNode, const size vertexCount, const size indexCount, const MeshCompression compression)
        {
            ryml::NodeRef propertiesNode = rootNode["properties"];
            propertiesNode.set_map();

            YAML::SerializeNumeric(propertiesNode["vertexCount"], vertexCount);
            YAML::SerializeNumeric(propertiesNode["indexCount"], indexCount);
            YAML::SerializeEnum(propertiesNode["compression"], compression, MeshCompressionToString);
        }
    }

    /* --- POLLING METHODS --- */

    std::optional<SerializedMesh> YAMLMeshSerializer::Serialize(const MeshSerializeInfo& serializeInfo, MeshID& outID) const
    {
        const size nodeCount = MANDATORY_NODE_COUNT + GetMetadataNodeCount(serializeInfo.metadata) + SETTINGS_NODE_COUNT + PROPERTIES_NODE_COUNT;
        const size arenaSize = GetMetadataArenaSize(serializeInfo.metadata) + SETTINGS_ARENA_SIZE + PROPERTIES_ARENA_SIZE;

        // Optimize geometry up front, as doing so changes the vertex and index counts that get written out
        const std::optional<Mesh> optimizedMesh = OptimizeGeometry(serializeInfo);
        const std::span<const Vertex> vertices = optimizedMesh.has_value() ? std::span<const Vertex>(optimizedMesh->vertices) : serializeInfo.vertices;
        const std::span<const uint32> indices = optimizedMesh.has_value() ? std::span<const uint32>(optimizedMesh->indices) : serializeInfo.indices;

        ryml::Tree tree(nodeCount, arenaSize);
        outID = MeshID(Sierra::RNG().Random<MeshID::ValueType>());

        ryml::NodeRef rootNode = tree.rootref();
        rootNode.set_map();

        SerializeID(rootNode, outID.GetValue());
        SerializeMetadata(rootNode, serializeInfo.metadata);
        SerializeSettings(rootNode, serializeInfo.settings);
        SerializeProperties(rootNode, vertices.size(), indices.size(), serializeInfo.compressionSettings.compression);

        const std::vector<char> data = ryml::emitrs_yaml<std::vector<char>>(tree);
        if (data.empty())
        {
            APP_WARNING("Could not YAML serialize mesh [{0}]", serializeInfo.metadata.name);
            return std::nullopt;
        }

        Sierra::WriteStream blob(sizeof(AssetHeader) + GetMeshMemorySize(vertices, indices));
        if (SerializeHeader(blob) != Sierra::StreamResult::Success)
        {
            APP_WARNING("Could not YAML serialize mesh [{0}], as writing its asset header to stream failed", serializeInfo.metadata.name);
            return std::nullopt;
        }

        if (SerializeBlob(blob, serializeInfo, vertices, indices) != Sierra::StreamResult::Success)
        {
            APP_WARNING("Could not YAML serialize mesh [{0}], as writing its blob to stream failed", serializeInfo.metadata.name);
            return std::nullopt;
        }

        SerializedMesh serializedMesh
        {
            .data = { reinterpret_cast<const uint8*>(data.data()), reinterpret_cast<const uint8*>(data.data()) + data.size() },
            .blob = blob.Release()
        };

        return serializedMesh;
    }

}
