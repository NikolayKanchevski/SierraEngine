//
// Created by Nikolay Kanchevski on 8.11.24.
//

#include "glTFModelLoader.h"

#include <fastgltf/core.hpp>
#include <fastgltf/types.hpp>
#include <fastgltf/tools.hpp>

#include "../../Textures/Loaders/AutoImageLoader.h"

namespace SierraEngine
{

    namespace
    {
        std::vector<ModelNode> LoadNodes(const fastgltf::Asset& asset)
        {
            // Meshes are flattened to one per primitive, so each glTF mesh starts where primitives of previous ones end
            std::vector<uint32> meshOffsets(asset.meshes.size());
            uint32 primitiveCount = 0;
            for (size i = 0; i < asset.meshes.size(); i++)
            {
                meshOffsets[i] = primitiveCount;
                primitiveCount += static_cast<uint32>(asset.meshes[i].primitives.size());
            }

            // Nodes no other node lists as a child are roots
            std::vector<bool> parented(asset.nodes.size(), false);
            for (const fastgltf::Node& nodeInfo : asset.nodes)
            {
                for (const size childIndex : nodeInfo.children)
                {
                    if (childIndex < parented.size()) parented[childIndex] = true;
                }
            }

            // Build trees top-down, so each child is complete before it is added; visited nodes are skipped, so cycles in malformed files end
            std::vector<bool> visited(asset.nodes.size(), false);
            const std::function<ModelNode(size)> LoadNode = [&asset, &meshOffsets, &visited, &LoadNode](const size nodeIndex) -> ModelNode
            {
                visited[nodeIndex] = true;
                const fastgltf::Node& nodeInfo = asset.nodes[nodeIndex];

                ModelNode node = { };
                node.name = nodeInfo.name;

                if (nodeInfo.meshIndex.has_value() && *nodeInfo.meshIndex < asset.meshes.size())
                {
                    const uint32 meshOffset = meshOffsets[*nodeInfo.meshIndex];
                    const size meshPrimitiveCount = asset.meshes[*nodeInfo.meshIndex].primitives.size();

                    node.meshIndices.reserve(meshPrimitiveCount);
                    for (size i = 0; i < meshPrimitiveCount; i++)
                    {
                        node.meshIndices.emplace_back(meshOffset + static_cast<uint32>(i));
                    }
                }

                node.children.reserve(nodeInfo.children.size());
                for (const size childIndex : nodeInfo.children)
                {
                    if (childIndex >= asset.nodes.size() || visited[childIndex]) continue;
                    node.children.emplace_back(LoadNode(childIndex));
                }

                return node;
            };

            std::vector<ModelNode> nodes = { };
            for (size i = 0; i < asset.nodes.size(); i++)
            {
                if (!parented[i]) nodes.emplace_back(LoadNode(i));
            }

            return nodes;
        }

        std::vector<ModelMesh> LoadMeshes(const fastgltf::Asset& asset, std::vector<Vertex>& vertexBuffer, std::vector<uint32>& indexBuffer)
        {
            std::vector<ModelMesh> meshes = { };
            meshes.reserve(asset.meshes.size());

            for (const fastgltf::Mesh& meshInfo : asset.meshes)
            {
                for (const fastgltf::Primitive& primitive : meshInfo.primitives)
                {
                    ModelMesh& mesh = meshes.emplace_back();
                    mesh.vertexOffset = static_cast<uint32>(vertexBuffer.size());
                    mesh.indexOffset = static_cast<uint32>(indexBuffer.size());

                    const fastgltf::Accessor& indexAccessor = asset.accessors[primitive.indicesAccessor.value()];
                    {
                        indexBuffer.reserve(indexBuffer.size() + indexAccessor.count);
                        fastgltf::iterateAccessor<uint32>(asset, indexAccessor, [&indexBuffer](const uint32 index) -> void {
                            indexBuffer.emplace_back(index);
                        });
                    }

                    const auto positionAttribute = primitive.findAttribute("POSITION");
                    if (positionAttribute != primitive.attributes.end())
                    {
                        const fastgltf::Accessor& positionAccessor = asset.accessors[positionAttribute->accessorIndex];
                        vertexBuffer.resize(vertexBuffer.size() + positionAccessor.count);
                        fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(asset, positionAccessor, [&mesh, &vertexBuffer](const fastgltf::math::fvec3 position, const size index) -> void {
                            vertexBuffer[mesh.vertexOffset + index].position = *reinterpret_cast<const Vector3*>(&position);
                        });
                    }

                    mesh.vertexCount = static_cast<uint32>(vertexBuffer.size() - mesh.vertexOffset);
                    mesh.indexCount = static_cast<uint32>(indexBuffer.size() - mesh.indexOffset);

                    const auto normalAttribute = primitive.findAttribute("NORMAL");
                    if (normalAttribute != primitive.attributes.end())
                    {
                        const fastgltf::Accessor& normalAccessor = asset.accessors[normalAttribute->accessorIndex];
                        fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(asset, normalAccessor, [&mesh, &vertexBuffer](const fastgltf::math::fvec3 normal, const size index) -> void {
                            vertexBuffer[mesh.vertexOffset + index].normal = *reinterpret_cast<const Vector3*>(&normal);
                        });
                    }

                    const auto UVAttribute = primitive.findAttribute("TEXCOORD_0");
                    if (UVAttribute != primitive.attributes.end())
                    {
                        const fastgltf::Accessor& UVAccessor = asset.accessors[UVAttribute->accessorIndex];
                        fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec2>(asset, UVAccessor, [&mesh, &vertexBuffer](const fastgltf::math::fvec2 UV, const size index) -> void {
                            vertexBuffer[mesh.vertexOffset + index].UV = *reinterpret_cast<const Vector2*>(&UV);
                        });
                    }

                    if (primitive.materialIndex.has_value())
                    {
                        mesh.materialIndex = static_cast<uint32>(*primitive.materialIndex);
                    }
                }
            }

            return meshes;
        }

        std::vector<LoadedImage> LoadImages(const fastgltf::Asset& asset)
        {
            std::vector<LoadedImage> images = { };
            images.reserve(asset.images.size());

            for (const fastgltf::Image& imageInfo : asset.images)
            {
                std::visit(fastgltf::visitor {
                    [](auto&) -> void { },
                    [&images, &imageInfo](const fastgltf::sources::Array& array)-> void
                    {
                        std::optional<LoadedImage> image = AutoImageLoader::Load({ .buffer = { reinterpret_cast<const uint8*>(array.bytes.data()), array.bytes.size() } });
                        if (image.has_value())
                        {
                            images.emplace_back(std::move(*image));
                            return;
                        }

                        APP_WARNING("Could not load image [{0}] of glTF model", imageInfo.name);
                    },
                    [&asset, &images, &imageInfo](const fastgltf::sources::BufferView& view) -> void
                    {
                        const fastgltf::BufferView& bufferView = asset.bufferViews[view.bufferViewIndex];
                        const fastgltf::Buffer& buffer = asset.buffers[bufferView.bufferIndex];

                        std::visit(fastgltf::visitor {
                            [](auto&) -> void { },
                            [&bufferView, &images, &imageInfo](const fastgltf::sources::Array& array) -> void
                            {
                                std::optional<LoadedImage> image = AutoImageLoader::Load({ .buffer = { reinterpret_cast<const uint8*>(array.bytes.data()) + bufferView.byteOffset, bufferView.byteLength } });
                                if (image.has_value())
                                {
                                    images.emplace_back(std::move(*image));
                                    return;
                                }

                                APP_WARNING("Could not load image [{0}] of glTF model", imageInfo.name);
                            }
                        }, buffer.data);
                    },
                }, imageInfo.data);
            }

            return images;
        }

        [[nodiscard]] Sierra::SamplerFilter FilterToSamplerFilter(const fastgltf::Filter filter)
        {
            switch (filter)
            {
                case fastgltf::Filter::Nearest:
                case fastgltf::Filter::NearestMipMapNearest:
                case fastgltf::Filter::NearestMipMapLinear:     return Sierra::SamplerFilter::Nearest;
                case fastgltf::Filter::Linear:
                case fastgltf::Filter::LinearMipMapNearest:
                case fastgltf::Filter::LinearMipMapLinear:      return Sierra::SamplerFilter::Linear;
            }

            return Sierra::SamplerFilter::Nearest;
        }

        std::vector<ModelTexture> LoadTextures(const fastgltf::Asset& asset)
        {
            std::vector<ModelTexture> textures = { };
            textures.reserve(asset.textures.size());

            for (const fastgltf::Texture& textureInfo : asset.textures)
            {
                ModelTexture& texture = textures.emplace_back();
                texture.name = !textureInfo.name.empty() ? std::string(textureInfo.name) : SR_FORMAT("Texture_[{0}]", textures.size());

                texture.imageIndex = static_cast<uint32>(*textureInfo.imageIndex);
                if (const auto samplerIndex = textureInfo.samplerIndex; samplerIndex.has_value())
                {
                    const fastgltf::Sampler& sampler = asset.samplers[*samplerIndex];

                    if (sampler.magFilter.has_value()) texture.filter = FilterToSamplerFilter(*sampler.magFilter);
                    else if (sampler.minFilter.has_value()) texture.filter = FilterToSamplerFilter(*sampler.minFilter);
                }
            }

            return textures;
        }

        std::vector<ModelMaterial> LoadMaterials(const fastgltf::Asset& asset)
        {
            std::vector<ModelMaterial> materials = { };
            materials.reserve(asset.materials.size());

            for (const fastgltf::Material& materialInfo : asset.materials)
            {
                ModelMaterial& material = materials.emplace_back();
                material.name = !materialInfo.name.empty() ? std::string(materialInfo.name) : SR_FORMAT("Material [{0}]", materials.size());

                material.albedo.tint = { materialInfo.pbrData.baseColorFactor.x(), materialInfo.pbrData.baseColorFactor.y(), materialInfo.pbrData.baseColorFactor.z() };
                if (const std::optional<fastgltf::TextureInfo>& textureInfo = materialInfo.pbrData.baseColorTexture; textureInfo.has_value())
                {
                    material.albedoTextureIndex = textureInfo->textureIndex;
                }

                // glTF has no Blinn-Phong exponent (its specular factor is a strength), so shininess is left at its default
                // Prefer strength texture, and fall back to color one
                if (materialInfo.specular.has_value())
                {
                    if (const std::optional<fastgltf::TextureInfo>& textureInfo = materialInfo.specular->specularTexture; textureInfo.has_value())
                    {
                        material.specularTextureIndex = textureInfo->textureIndex;
                    }
                    else if (const std::optional<fastgltf::TextureInfo>& colorTextureInfo = materialInfo.specular->specularColorTexture; colorTextureInfo.has_value())
                    {
                        material.specularTextureIndex = colorTextureInfo->textureIndex;
                    }
                }

                if (const std::optional<fastgltf::NormalTextureInfo>& textureInfo = materialInfo.normalTexture; textureInfo.has_value())
                {
                    material.normalTextureIndex = textureInfo->textureIndex;
                }
            }

            return materials;
        }
    }

    /* --- POLLING METHODS --- */

    std::optional<LoadedModel> glTFModelLoader::Load(const ModelLoadInfo& loadInfo) const
    {
        std::vector<uint8> buffer = { };
        if (loadInfo.stream.ReadToEnd(buffer) != Sierra::StreamResult::Success)
        {
            APP_INFO("Could not read glTF model from stream");
            return std::nullopt;
        }

        fastgltf::Expected<fastgltf::GltfDataBuffer> data = fastgltf::GltfDataBuffer::FromSpan({ reinterpret_cast<std::byte*>(buffer.data()), buffer.size() });
        if (data.error() != fastgltf::Error::None)
        {
            return std::nullopt;
        }

        constexpr fastgltf::Extensions EXTENSIONS = fastgltf::Extensions::KHR_materials_specular;
        fastgltf::Parser parser(EXTENSIONS);

        constexpr fastgltf::Options OPTIONS = fastgltf::Options::LoadExternalBuffers | fastgltf::Options::LoadExternalImages;
        fastgltf::Expected<fastgltf::Asset> asset = parser.loadGltf(data.get(), std::filesystem::temp_directory_path(), OPTIONS);
        if (asset.error() != fastgltf::Error::None)
        {
            return std::nullopt;
        }

        LoadedModel model = { };
        model.nodes = LoadNodes(asset.get());
        model.meshes = LoadMeshes(asset.get(), model.vertices, model.indices);
        model.images = LoadImages(asset.get());
        model.textures = LoadTextures(asset.get());
        model.materials = LoadMaterials(asset.get());

        return model;
    }

}