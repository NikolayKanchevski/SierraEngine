//
// Created by Nikolay Kanchevski on 30.12.24.
//

#include "YAMLModelSerializer.h"

#include <Sierra/src/Memory/WriteStream.h>
#include <Sierra/src/Utilities/RNG.h>

#include "../../Formats/YAML.h"
#include "../../Meshes/Serializers/YAMLMeshSerializer.h"
#include "../../Textures/Serializers/YAMLTextureSerializer.h"
#include "../../Materials/Serializers/YAMLMaterialSerializer.h"

namespace SierraEngine
{

    namespace
    {
        constexpr size SETTINGS_NODE_COUNT = 1; // Node
        constexpr size SETTINGS_ARENA_SIZE = 0;

        [[nodiscard]] size GetPropertiesNodeCount(const LoadedModel& model) noexcept
        {
            // Node + (estimated node count * members) + (meshes node + members) + (textures node + members) + (materials node + members)
            return 1 + (32 * 2) + (1 + model.meshes.size() * 3) + (1 + model.textures.size()) + (1 + model.materials.size());
        }

        [[nodiscard]] size GetPropertiesArenaSize(const LoadedModel& model) noexcept
        {
            // (Estimated node count * cost) + (mesh count * (mesh + material)) + (texture count * cost) + (material count * cost)
            return (32 * 2) + (model.meshes.size() * (20 + 20)) + (model.textures.size() * 20) + (model.materials.size() * 20);
        }

        void SerializeNode(ryml::NodeRef parent, const ModelNode& nodeInfo) noexcept
        {
            ryml::NodeRef nodeNode = parent.append_child();
            nodeNode.set_map();

            YAML::SerializeString(nodeNode["name"], nodeInfo.name);
            YAML::SerializeContainer(nodeNode["meshIndices"], std::span(nodeInfo.meshIndices), YAML::SerializeNumeric, true); // Cost: ~2 chars each

            for (const ModelNode& child : nodeInfo.children)
            {
                ryml::NodeRef childrenNode = nodeNode["children"];
                childrenNode.set_seq();

                SerializeNode(childrenNode, child);
            }
        }

        void SerializeNodes(ryml::NodeRef parent, const std::span<const ModelNode> nodes) noexcept
        {
            ryml::NodeRef nodesNode = parent["nodes"];
            nodesNode.set_seq();

            for (const ModelNode& modelNode : nodes)
            {
                SerializeNode(nodesNode, modelNode);
            }
        }

        // Textures only get a purpose from the material slots they are used in, so each takes the type of the first slot it is found in
        [[nodiscard]] std::vector<TextureType> GetTextureTypes(const LoadedModel& model)
        {
            std::vector<TextureType> types(model.textures.size(), TextureType::Unknown);
            const auto AssignType = [&model, &types](const std::optional<size> textureIndex, const TextureType type) -> void
            {
                if (!textureIndex.has_value() || *textureIndex >= types.size()) return;

                TextureType& textureType = types[*textureIndex];
                if (textureType == TextureType::Unknown) textureType = type;
                else if (textureType != type) APP_WARNING("Model texture [{0}] is used as more than one type, so it is kept as the first one it was found as", model.textures[*textureIndex].name);
            };

            for (const ModelMaterial& material : model.materials)
            {
                AssignType(material.albedoTextureIndex, TextureType::Albedo);
                AssignType(material.specularTextureIndex, TextureType::Specular);
                AssignType(material.normalTextureIndex, TextureType::Normal);
            }

            return types;
        }

        void SerializeTextures(ryml::NodeRef parent, const ModelSerializeInfo& serializeInfo, SerializedModelDependencies& outDependencies) noexcept
        {
            ryml::NodeRef texturesNode = parent["textures"];
            texturesNode.set_seq();

            const std::span<const ModelTexture> textures = serializeInfo.model.textures;
            const std::vector<TextureType> textureTypes = GetTextureTypes(serializeInfo.model);
            outDependencies.textures.resize(textures.size());

            for (size i = 0; i < textures.size(); i++)
            {
                const ModelTexture& texture = textures[i];
                const std::span<const LoadedImage> images = serializeInfo.model.images;

                if (texture.imageIndex >= images.size())
                {
                    APP_WARNING("Could not load image with index [{0}] of model texture [{1}], as it is invalid", texture.imageIndex, texture.name);
                    continue;
                }

                const std::array<LoadedImageLevel, 1> levels = {
                    LoadedImageLevel {
                        .layers = std::span(images).subspan(texture.imageIndex, 1)
                    }
                };

                TextureSerializeInfo textureSerializeInfo
                {
                    .metadata = serializeInfo.metadata,
                    .settings = {
                        .filter = static_cast<TextureFilter>(texture.filter)
                    },
                    .type = textureTypes[i],
                    .compressionSettings = serializeInfo.textureCompressionSettings,
                    .levels = levels
                };
                textureSerializeInfo.metadata.name = texture.name;

                TextureID ID = { };
                std::optional<SerializedTexture> serializedTexture = YAMLTextureSerializer().Serialize(textureSerializeInfo, ID);

                ryml::NodeRef child = texturesNode.append_child();
                child.save(ID.GetValue()); // Cost: ~20 chars
                child.set_val_style(ryml::VAL_PLAIN);

                if (!serializedTexture.has_value())
                {
                    APP_WARNING("Could not serialize texture [{0}], which is a dependency of YAML model", texture.name);
                    continue;
                }

                outDependencies.textures[i].emplace(SerializedModelTextureDependency {
                    .ID = ID,
                    .name = texture.name,
                    .texture = std::move(*serializedTexture)
                });
            }
        }

        void SerializeMaterials(ryml::NodeRef parent, const ModelSerializeInfo& serializeInfo, SerializedModelDependencies& outDependencies) noexcept
        {
            ryml::NodeRef materialsNode = parent["materials"];
            materialsNode.set_seq();

            outDependencies.materials.resize(serializeInfo.model.materials.size());
            for (size i = 0; i < serializeInfo.model.materials.size(); i++)
            {
                const ModelMaterial& material = serializeInfo.model.materials[i];

                MaterialSerializeInfo materialSerializeInfo
                {
                    .metadata = serializeInfo.metadata,
                    .settings = {
                        .albedo = {
                            .tint = material.albedo.tint,
                        },
                        .specular = {
                            .shininess = material.specular.shininess
                        },
                        .normal = {

                        },
                        .alphaMode = material.alphaMode,
                        .cullMode = material.cullMode
                    }
                };
                materialSerializeInfo.metadata.name = material.name;

                MaterialSettings& settings = materialSerializeInfo.settings;
                const auto GetTexture = [&textures = outDependencies.textures](const std::optional<size>& textureIndex) -> std::optional<TextureID>
                {
                    if (!textureIndex.has_value() || *textureIndex >= textures.size())
                        return std::nullopt;

                    const std::optional<SerializedModelTextureDependency>& texture = textures[*textureIndex];
                    if (!texture.has_value()) return std::nullopt;

                    return texture->ID;
                };

                settings.albedo.texture = GetTexture(material.albedoTextureIndex);
                settings.specular.texture = GetTexture(material.specularTextureIndex);
                settings.normal.texture = GetTexture(material.normalTextureIndex);

                MaterialID ID = { };
                std::optional<SerializedMaterial> serializedMaterial = YAMLMaterialSerializer().Serialize(materialSerializeInfo, ID);

                ryml::NodeRef child = materialsNode.append_child();
                child.save(ID.GetValue()); // Cost: ~20 chars
                child.set_val_style(ryml::VAL_PLAIN);

                if (!serializedMaterial.has_value())
                {
                    APP_WARNING("Could not serialize material [{0}], which is a dependency of YAML model", material.name);
                    continue;
                }

                outDependencies.materials[i].emplace(SerializedModelMaterialDependency {
                    .ID = ID,
                    .name = material.name,
                    .material = std::move(*serializedMaterial)
                });
            }
        }

        // Meshes are named after the first node drawing them, numbered when that node draws several, with names already taken suffixed by the mesh's index
        [[nodiscard]] std::vector<std::string> GetMeshNames(const LoadedModel& model)
        {
            std::vector<std::string> names(model.meshes.size());
            const std::function<void(const ModelNode&)> NameMeshes = [&names, &NameMeshes](const ModelNode& node) -> void
            {
                const std::string_view nodeName = !node.name.empty() ? std::string_view(node.name) : "Mesh";
                for (size i = 0; i < node.meshIndices.size(); i++)
                {
                    const uint32 meshIndex = node.meshIndices[i];
                    if (meshIndex >= names.size() || !names[meshIndex].empty()) continue;

                    names[meshIndex] = node.meshIndices.size() > 1 ? SR_FORMAT("{0}_{1}", nodeName, i) : std::string(nodeName);
                }

                for (const ModelNode& child : node.children)
                {
                    NameMeshes(child);
                }
            };

            for (const ModelNode& node : model.nodes)
            {
                NameMeshes(node);
            }

            for (size i = 0; i < names.size(); i++)
            {
                if (names[i].empty()) names[i] = SR_FORMAT("Mesh_[{0}]", i);
                if (std::ranges::find(names.begin(), names.begin() + static_cast<std::ptrdiff_t>(i), names[i]) != names.begin() + static_cast<std::ptrdiff_t>(i)) names[i] = SR_FORMAT("{0}_[{1}]", names[i], i);
            }

            return names;
        }

        void SerializeMeshes(ryml::NodeRef parent, const ModelSerializeInfo& serializeInfo, SerializedModelDependencies& outDependencies) noexcept
        {
            ryml::NodeRef meshesNode = parent["meshes"];
            meshesNode.set_seq();

            const std::span<const Vertex> vertices = serializeInfo.model.vertices;
            const std::span<const uint32> indices = serializeInfo.model.indices;
            const std::vector<std::string> names = GetMeshNames(serializeInfo.model);

            outDependencies.meshes.resize(serializeInfo.model.meshes.size());
            for (size i = 0; i < serializeInfo.model.meshes.size(); i++)
            {
                const ModelMesh& mesh = serializeInfo.model.meshes[i];

                // Every mesh gets an entry, so indices of nodes keep pointing at the right ones even when serializing one fails
                ryml::NodeRef child = meshesNode.append_child();
                child.set_map();

                if (mesh.materialIndex.has_value() && *mesh.materialIndex < outDependencies.materials.size())
                {
                    if (const std::optional<SerializedModelMaterialDependency>& material = outDependencies.materials[*mesh.materialIndex]; material.has_value())
                    {
                        YAML::SerializeNumeric(child["material"], material->ID.GetValue()); // Cost: ~20 chars
                    }
                }

                if (static_cast<size>(mesh.vertexOffset) + mesh.vertexCount > vertices.size() || static_cast<size>(mesh.indexOffset) + mesh.indexCount > indices.size())
                {
                    APP_WARNING("Could not serialize mesh [{0}], which is a dependency of YAML model, as it exceeds the bounds of the model's geometry", names[i]);
                    continue;
                }

                MeshSerializeInfo meshSerializeInfo
                {
                    .metadata = serializeInfo.metadata,
                    .compressionSettings = serializeInfo.meshCompressionSettings,
                    .optimizer = serializeInfo.meshOptimizer,
                    .vertices = vertices.subspan(mesh.vertexOffset, mesh.vertexCount),
                    .indices = indices.subspan(mesh.indexOffset, mesh.indexCount)
                };
                meshSerializeInfo.metadata.name = names[i];

                MeshID ID = { };
                std::optional<SerializedMesh> serializedMesh = YAMLMeshSerializer().Serialize(meshSerializeInfo, ID);
                if (!serializedMesh.has_value())
                {
                    APP_WARNING("Could not serialize mesh [{0}], which is a dependency of YAML model", names[i]);
                    continue;
                }

                YAML::SerializeNumeric(child["mesh"], ID.GetValue()); // Cost: ~20 chars
                outDependencies.meshes[i].emplace(SerializedModelMeshDependency {
                    .ID = ID,
                    .name = names[i],
                    .mesh = std::move(*serializedMesh)
                });
            }
        }

        void SerializeSettings(ryml::NodeRef rootNode, const ModelSettings&)
        {
            ryml::NodeRef settingsNode = rootNode["settings"];
            settingsNode.set_map(ryml::FLOW_SPC);
        }

        void SerializeProperties(ryml::NodeRef rootNode, const ModelSerializeInfo& serializeInfo, SerializedModelDependencies& outDependencies)
        {
            ryml::NodeRef propertiesNode = rootNode["properties"];
            propertiesNode.set_map();

            SerializeNodes(propertiesNode, serializeInfo.model.nodes);
            SerializeTextures(propertiesNode, serializeInfo, outDependencies);
            SerializeMaterials(propertiesNode, serializeInfo, outDependencies);
            SerializeMeshes(propertiesNode, serializeInfo, outDependencies);
        }
    }

    /* --- POLLING METHODS --- */

    std::optional<SerializedModel> YAMLModelSerializer::Serialize(const ModelSerializeInfo& serializeInfo, SerializedModelDependencies& outDependencies, ModelID& outID) const
    {
        const size nodeCount = MANDATORY_NODE_COUNT + GetMetadataNodeCount(serializeInfo.metadata) + SETTINGS_NODE_COUNT + GetPropertiesNodeCount(serializeInfo.model);
        const size arenaSize = GetMetadataArenaSize(serializeInfo.metadata) + SETTINGS_ARENA_SIZE + GetPropertiesArenaSize(serializeInfo.model);

        ryml::Tree tree(nodeCount, arenaSize);
        outID = ModelID(Sierra::RNG().Random<ModelID::ValueType>());

        ryml::NodeRef rootNode = tree.rootref();
        rootNode.set_map();

        SerializeID(rootNode, outID.GetValue());
        SerializeMetadata(rootNode, serializeInfo.metadata);
        SerializeSettings(rootNode, serializeInfo.settings);
        SerializeProperties(rootNode, serializeInfo, outDependencies);

        const std::vector<char> data = ryml::emitrs_yaml<std::vector<char>>(tree);
        if (data.empty())
        {
            APP_WARNING("Could not YAML serialize model!");
            return std::nullopt;
        }

        // Geometry lives in mesh assets, so blob only holds the header
        Sierra::WriteStream blob(sizeof(AssetHeader));
        if (SerializeHeader(blob) != Sierra::StreamResult::Success)
        {
            APP_WARNING("Could not YAML serialize model, as writing its asset header to stream failed");
            return std::nullopt;
        }

        SerializedModel serializedModel
        {
            .data = { reinterpret_cast<const uint8*>(data.data()), reinterpret_cast<const uint8*>(data.data()) + data.size() },
            .blob = blob.Release()
        };

        return serializedModel;
    }

}
