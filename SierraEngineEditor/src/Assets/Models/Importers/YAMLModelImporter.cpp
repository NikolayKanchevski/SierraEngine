//
// Created by Nikolay Kanchevski on 12.08.25.
//

#include "YAMLModelImporter.h"

#include "../../Formats/YAML.h"

namespace SierraEngine
{

    namespace
    {
        [[nodiscard]] std::optional<ModelSettings> ImportSettings(const ryml::ConstNodeRef rootNode) noexcept
        {
            const ryml::ConstNodeRef settingsNode = rootNode.find_child("settings");
            if (settingsNode.invalid()) return std::nullopt;

            ModelSettings settings = { };

            return settings;
        }

        [[nodiscard]] std::optional<ModelNode> ImportNode(const ryml::ConstNodeRef nodeNode) noexcept
        {
            if (nodeNode.invalid()) return std::nullopt;

            ModelNode node = { };
            node.name = YAML::ImportString(nodeNode.find_child("name")).value_or("Node");
            node.meshIndices = YAML::ImportContainer<uint32>(nodeNode.find_child("meshIndices"), YAML::ImportNumeric<uint32>).value_or(std::vector<uint32>{ });

            if (const ryml::ConstNodeRef children = nodeNode.find_child("children"); !children.invalid())
            {
                node.children.reserve(children.num_children());
                for (const ryml::ConstNodeRef child : children.children())
                {
                    if (std::optional<ModelNode> importedChild = ImportNode(child); importedChild.has_value())
                    {
                        node.children.emplace_back(std::move(*importedChild));
                    }
                }
            }

            return node;
        }

        [[nodiscard]] std::vector<ModelNode> ImportNodes(const ryml::ConstNodeRef propertiesNode) noexcept
        {
            const ryml::ConstNodeRef nodesNode = propertiesNode.find_child("nodes");
            if (nodesNode.invalid()) return { };

            std::vector<ModelNode> nodes;
            nodes.reserve(nodesNode.num_children());

            for (const ryml::ConstNodeRef nodeNode : nodesNode.children())
            {
                if (std::optional<ModelNode> importedNode = ImportNode(nodeNode); importedNode.has_value())
                {
                    nodes.emplace_back(std::move(*importedNode));
                }
            }

            return nodes;
        }

        [[nodiscard]] std::vector<ModelMeshReference> ImportMeshes(const ryml::ConstNodeRef propertiesNode) noexcept
        {
            const ryml::ConstNodeRef meshesNode = propertiesNode.find_child("meshes");
            if (meshesNode.invalid()) return { };

            std::vector<ModelMeshReference> meshes = { };
            meshes.reserve(meshesNode.num_children());

            // Entries without a mesh are kept, so indices of nodes keep pointing at the right ones
            for (const ryml::ConstNodeRef meshNode : meshesNode.children())
            {
                const std::optional<AssetID> material = YAML::ImportNumeric<AssetID>(meshNode.find_child("material"));
                meshes.emplace_back(ModelMeshReference {
                    .mesh = MeshID(YAML::ImportNumeric<AssetID>(meshNode.find_child("mesh")).value_or(0)),
                    .material = material.has_value() ? std::optional(MaterialID(*material)) : std::nullopt
                });
            }

            return meshes;
        }

        [[nodiscard]] std::vector<TextureID> ImportTextures(const ryml::ConstNodeRef propertiesNode) noexcept
        {
            const ryml::ConstNodeRef texturesNode = propertiesNode.find_child("textures");
            if (texturesNode.invalid()) return { };

            std::vector<TextureID> textures = { };
            textures.reserve(texturesNode.num_children());

            for (const ryml::ConstNodeRef textureNode : texturesNode.children())
            {
                const std::optional<AssetID> ID = YAML::ImportNumeric<AssetID>(textureNode);
                if (!ID.has_value())
                    continue;

                textures.emplace_back(*ID);
            }

            return textures;
        }

        [[nodiscard]] std::vector<MaterialID> ImportMaterials(const ryml::ConstNodeRef propertiesNode) noexcept
        {
            const ryml::ConstNodeRef materialsNode = propertiesNode.find_child("materials");
            if (materialsNode.invalid()) return { };

            std::vector<MaterialID> materials = { };
            materials.reserve(materialsNode.num_children());

            for (const ryml::ConstNodeRef materialNode : materialsNode.children())
            {
                const std::optional<AssetID> ID = YAML::ImportNumeric<AssetID>(materialNode);
                if (!ID.has_value())
                    continue;

                materials.emplace_back(*ID);
            }

            return materials;
        }

        [[nodiscard]] std::optional<ModelProperties> ImportProperties(const ryml::ConstNodeRef rootNode)
        {
            const ryml::ConstNodeRef propertiesNode = rootNode.find_child("properties");
            if (propertiesNode.invalid()) return std::nullopt;

            ModelProperties properties
            {
                .nodes = ImportNodes(propertiesNode),
                .meshes = ImportMeshes(propertiesNode),
                .textures = ImportTextures(propertiesNode),
                .materials = ImportMaterials(propertiesNode)
            };

            return properties;
        }
    }

    /* --- CONSTRUCTORS --- */

    YAMLModelImporter::YAMLModelImporter(const SerializedAssetData& data) noexcept
        : tree(ryml::parse_in_arena(ryml::to_csubstr(std::string_view(reinterpret_cast<const char*>(data.data()), data.size())))), rootNode(tree.rootref())
    {

    }

    /* --- POLLING METHODS --- */

    std::optional<ModelID> YAMLModelImporter::ImportID() const
    {
        const std::optional<AssetID> ID = YAMLImporter::ImportID(rootNode);

        if (!ID.has_value())
            return std::nullopt;

        return ModelID(*ID);
    }

    std::optional<AssetMetadata> YAMLModelImporter::ImportMetadata() const
    {
        return YAMLImporter::ImportMetadata(rootNode);
    }

    std::optional<ImportedModel> YAMLModelImporter::Import(Sierra::Stream& blob) const
    {
        AssetHeader header = { };
        if (blob.ReadAs<AssetHeader>(header) != Sierra::StreamResult::Success)
        {
            APP_WARNING("Cannot YAML import model, as its header could not be read");
            return std::nullopt;
        }

        if (header.signature.type != TYPE_SIGNATURE)
        {
            APP_WARNING("Cannot YAML import model, as it is in fact not a texture");
            return std::nullopt;
        }

        if (header.signature.format != FORMAT_SIGNATURE)
        {
            APP_WARNING("Cannot YAML import model, as it was not serialized with YAML");
            return std::nullopt;
        }

        if (header.version > GetVersion())
        {
            APP_WARNING("Cannot YAML import model, as it was serialized with a newer version of YAML");
            return std::nullopt;
        }

        if (header.version.GetMajor() < GetVersion().GetMajor())
        {
            APP_WARNING("Cannot YAML import model, as it was serialized before its geometry was split into mesh assets, so it must be serialized again");
            return std::nullopt;
        }

        const std::optional<ModelID> ID = ImportID();
        if (!ID.has_value())
        {
            APP_WARNING("Cannot YAML import model, as its ID is corrupted");
            return std::nullopt;
        }

        std::optional<AssetMetadata> metadata = ImportMetadata();
        if (!metadata.has_value())
        {
            APP_WARNING("Cannot YAML import model, as its metadata is corrupted");
            return std::nullopt;
        }

        std::optional<ModelSettings> settings = ImportSettings(rootNode);
        if (!settings.has_value())
        {
            APP_WARNING("Cannot YAML import model [{0}], as its settings are corrupted", metadata->name);
            return std::nullopt;
        }

        std::optional<ModelProperties> properties = ImportProperties(rootNode);
        if (!properties.has_value())
        {
            APP_WARNING("Cannot YAML import model, as its properties are corrupted");
            return std::nullopt;
        }

        ImportedModel model
        {
            .ID = ModelID(ID->GetValue()),
            .header = std::move(header),
            .metadata = std::move(*metadata),
            .settings = std::move(*settings),
            .properties = std::move(*properties)
        };

        return model;
    }

}