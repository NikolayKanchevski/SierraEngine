//
// Created by Nikolay Kanchevski on 8.11.24.
//

#include "glTFModelLoader.h"

#include <SierraEngine/src/Assets/Meshes/TangentGenerator.h>

#undef Array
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
            std::vector<u32> meshOffsets(asset.meshes.size());
            u32 primitiveCount = 0;
            for (size i = 0; i < asset.meshes.size(); i++)
            {
                meshOffsets[i] = primitiveCount;
                primitiveCount += static_cast<u32>(asset.meshes[i].primitives.size());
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
                    const u32 meshOffset = meshOffsets[*nodeInfo.meshIndex];
                    const size meshPrimitiveCount = asset.meshes[*nodeInfo.meshIndex].primitives.size();

                    node.meshIndices.reserve(meshPrimitiveCount);
                    for (size i = 0; i < meshPrimitiveCount; i++)
                    {
                        node.meshIndices.emplace_back(meshOffset + static_cast<u32>(i));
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

        std::vector<ModelMesh> LoadMeshes(const fastgltf::Asset& asset, std::vector<Vertex>& vertexBuffer, std::vector<u32>& indexBuffer)
        {
            std::vector<ModelMesh> meshes = { };
            meshes.reserve(asset.meshes.size());

            for (const fastgltf::Mesh& meshInfo : asset.meshes)
            {
                for (const fastgltf::Primitive& primitive : meshInfo.primitives)
                {
                    ModelMesh& mesh = meshes.emplace_back();
                    mesh.vertexOffset = static_cast<u32>(vertexBuffer.size());
                    mesh.indexOffset = static_cast<u32>(indexBuffer.size());

                    const auto positionAttribute = primitive.findAttribute("POSITION");
                    if (positionAttribute != primitive.attributes.end())
                    {
                        const fastgltf::Accessor& positionAccessor = asset.accessors[positionAttribute->accessorIndex];
                        vertexBuffer.resize(vertexBuffer.size() + positionAccessor.count);

                        f32x3 minimum = f32x3(std::numeric_limits<f32>::max());
                        f32x3 maximum = f32x3(std::numeric_limits<f32>::lowest());
                        fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(asset, positionAccessor, [&](const fastgltf::math::fvec3 position, const size index) -> void
                        {
                            const f32x3 vertexPosition = *reinterpret_cast<const f32x3*>(&position);
                            vertexBuffer[mesh.vertexOffset + index].position = vertexPosition;

                            minimum = glm::min(minimum, vertexPosition);
                            maximum = glm::max(maximum, vertexPosition);
                        });

                        if (positionAccessor.count > 0)
                        {
                            MeshBounds& bounds = mesh.bounds;
                            bounds.center = (minimum + maximum) * 0.5f;
                            bounds.extents = (maximum - minimum) * 0.5f;
                            bounds.radius = glm::length(bounds.extents);
                        }
                    }

                    const u32 loadedVertexCount = static_cast<u32>(vertexBuffer.size() - mesh.vertexOffset);

                    // Primitives without indices draw their vertices in order
                    if (primitive.indicesAccessor.has_value())
                    {
                        const fastgltf::Accessor& indexAccessor = asset.accessors[*primitive.indicesAccessor];
                        indexBuffer.reserve(indexBuffer.size() + indexAccessor.count);
                        fastgltf::iterateAccessor<u32>(asset, indexAccessor, [&indexBuffer](const u32 index) -> void {
                            indexBuffer.emplace_back(index);
                        });
                    }
                    else
                    {
                        indexBuffer.reserve(indexBuffer.size() + loadedVertexCount);
                        for (u32 i = 0; i < loadedVertexCount; i++) indexBuffer.emplace_back(i);
                    }
                    mesh.indexCount = static_cast<u32>(indexBuffer.size() - mesh.indexOffset);

                    const auto normalAttribute = primitive.findAttribute("NORMAL");
                    if (normalAttribute != primitive.attributes.end())
                    {
                        const fastgltf::Accessor& normalAccessor = asset.accessors[normalAttribute->accessorIndex];
                        fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(asset, normalAccessor, [&mesh, &vertexBuffer](const fastgltf::math::fvec3 normal, const size index) -> void {
                            vertexBuffer[mesh.vertexOffset + index].normal = *reinterpret_cast<const f32x3*>(&normal);
                        });
                    }

                    const auto UVAttribute = primitive.findAttribute("TEXCOORD_0");
                    if (UVAttribute != primitive.attributes.end())
                    {
                        const fastgltf::Accessor& UVAccessor = asset.accessors[UVAttribute->accessorIndex];
                        fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec2>(asset, UVAccessor, [&mesh, &vertexBuffer](const fastgltf::math::fvec2 UV, const size index) -> void {
                            vertexBuffer[mesh.vertexOffset + index].UV = *reinterpret_cast<const f32x2*>(&UV);
                        });
                    }

                    const auto tangentAttribute = primitive.findAttribute("TANGENT");
                    if (tangentAttribute != primitive.attributes.end())
                    {
                        const fastgltf::Accessor& tangentAccessor = asset.accessors[tangentAttribute->accessorIndex];
                        fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec4>(asset, tangentAccessor, [&mesh, &vertexBuffer](const fastgltf::math::fvec4 tangent, const size index) -> void {
                            vertexBuffer[mesh.vertexOffset + index].tangent = *reinterpret_cast<const f32x4*>(&tangent);
                        });
                    }
                    else
                    {
                        // Generating tangents splits vertices on seams, so the primitive's vertices are swapped out for the new ones
                        Mesh loadedMesh
                        {
                            .vertices = std::vector<Vertex>(vertexBuffer.begin() + mesh.vertexOffset, vertexBuffer.end()),
                            .indices = std::vector<u32>(indexBuffer.begin() + mesh.indexOffset, indexBuffer.end())
                        };
                        TangentGenerator::Generate(loadedMesh);

                        vertexBuffer.resize(mesh.vertexOffset);
                        vertexBuffer.insert(vertexBuffer.end(), loadedMesh.vertices.begin(), loadedMesh.vertices.end());
                        std::ranges::copy(loadedMesh.indices, indexBuffer.begin() + mesh.indexOffset);
                    }
                    mesh.vertexCount = static_cast<u32>(vertexBuffer.size() - mesh.vertexOffset);

                    if (primitive.materialIndex.has_value())
                    {
                        mesh.materialIndex = static_cast<u32>(*primitive.materialIndex);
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
                        std::optional<LoadedImage> image = AutoImageLoader::Load({ .buffer = { reinterpret_cast<const u8*>(array.bytes.data()), array.bytes.size() } });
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
                                std::optional<LoadedImage> image = AutoImageLoader::Load({ .buffer = { reinterpret_cast<const u8*>(array.bytes.data()) + bufferView.byteOffset, bufferView.byteLength } });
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

                texture.imageIndex = static_cast<u32>(*textureInfo.imageIndex);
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
        std::vector<u8> buffer = { };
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