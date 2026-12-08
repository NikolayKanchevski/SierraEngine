//
// Created by Nikolay Kanchevski on 16.07.24.
//

#include "YAMLTextureSerializer.h"

#include <Sierra/src/Memory/WriteStream.h>
#include <Sierra/src/Utilities/RNG.h>

#include "../../Formats/YAML.h"

namespace SierraEngine
{

    namespace
    {
        // Node + members
        constexpr size SETTINGS_NODE_COUNT = 1 + 1;
        constexpr size SETTINGS_ARENA_SIZE = 0;

        // Node + members
        constexpr size PROPERTIES_NODE_COUNT = 1 + 6;

        // Width + height + levels + layers
        constexpr size PROPERTIES_ARENA_SIZE = 6 + 6 + 2 + 1;

        std::string_view TextureTypeToString(const TextureType type)
        {
            switch (type)
            {
                case TextureType::Albedo:   return "Albedo";
                case TextureType::Specular: return "Specular";
                case TextureType::Normal:   return "Normal";
                case TextureType::Skybox:   return "Skybox";
                default:                    break;
            }

            return "Unknown";
        }

        std::string_view TextureFilterToString(const TextureFilter filter)
        {
            switch (filter)
            {
                case TextureFilter::Pixelated:    return "Pixelated";
                case TextureFilter::Smooth:       return "Smooth";
            }

            std::unreachable();
        }

        std::string_view ImageFormatToString(const Sierra::ImageFormat format)
        {
            using enum Sierra::ImageFormat;

            switch (format)
            {
                case Undefined:                                  return "Undefined";
                case R8_Int:                                     return "R8_Int";
                case R8_UInt:                                    return "R8_UInt";
                case R8_Norm:                                    return "R8_Norm";
                case R8_UNorm:                                   return "R8_UNorm";
                case R8_SRGB:                                    return "R8_SRGB";
                case R8G8_Int:                                   return "R8G8_Int";
                case R8G8_UInt:                                  return "R8G8_UInt";
                case R8G8_Norm:                                  return "R8G8_Norm";
                case R8G8_UNorm:                                 return "R8G8_UNorm";
                case R8G8_SRGB:                                  return "R8G8_SRGB";
                case R8G8B8_Int:                                 return "R8G8B8_Int";
                case R8G8B8_UInt:                                return "R8G8B8_UInt";
                case R8G8B8_Norm:                                return "R8G8B8_Norm";
                case R8G8B8_UNorm:                               return "R8G8B8_UNorm";
                case R8G8B8_SRGB:                                return "R8G8B8_SRGB";
                case R8G8B8A8_Int:                               return "R8G8B8A8_Int";
                case R8G8B8A8_UInt:                              return "R8G8B8A8_UInt";
                case R8G8B8A8_Norm:                              return "R8G8B8A8_Norm";
                case R8G8B8A8_UNorm:                             return "R8G8B8A8_UNorm";
                case R8G8B8A8_SRGB:                              return "R8G8B8A8_SRGB";
                case B8G8R8A8_UNorm:                             return "B8G8R8A8_UNorm";
                case B8G8R8A8_SRGB:                              return "B8G8R8A8_SRGB";
                case R16_Int:                                    return "R16_Int";
                case R16_UInt:                                   return "R16_UInt";
                case R16_Norm:                                   return "R16_Norm";
                case R16_UNorm:                                  return "R16_UNorm";
                case R16_Float:                                  return "R16_Float";
                case R16G16_Int:                                 return "R16G16_Int";
                case R16G16_UInt:                                return "R16G16_UInt";
                case R16G16_Norm:                                return "R16G16_Norm";
                case R16G16_UNorm:                               return "R16G16_UNorm";
                case R16G16_Float:                               return "R16G16_Float";
                case R16G16B16_Int:                              return "R16G16B16_Int";
                case R16G16B16_UInt:                             return "R16G16B16_UInt";
                case R16G16B16_Norm:                             return "R16G16B16_Norm";
                case R16G16B16_UNorm:                            return "R16G16B16_UNorm";
                case R16G16B16_Float:                            return "R16G16B16_Float";
                case R16G16B16A16_Int:                           return "R16G16B16A16_Int";
                case R16G16B16A16_UInt:                          return "R16G16B16A16_UInt";
                case R16G16B16A16_Norm:                          return "R16G16B16A16_Norm";
                case R16G16B16A16_UNorm:                         return "R16G16B16A16_UNorm";
                case R16G16B16A16_Float:                         return "R16G16B16A16_Float";
                case R32_Int:                                    return "R32_Int";
                case R32_UInt:                                   return "R32_UInt";
                case R32_Float:                                  return "R32_Float";
                case R32G32_Int:                                 return "R32G32_Int";
                case R32G32_UInt:                                return "R32G32_UInt";
                case R32G32_Float:                               return "R32G32_Float";
                case R32G32B32_Int:                              return "R32G32B32_Int";
                case R32G32B32_UInt:                             return "R32G32B32_UInt";
                case R32G32B32_Float:                            return "R32G32B32_Float";
                case R32G32B32A32_Int:                           return "R32G32B32A32_Int";
                case R32G32B32A32_UInt:                          return "R32G32B32A32_UInt";
                case R32G32B32A32_Float:                         return "R32G32B32A32_Float";
                case R64_Int:                                    return "R64_Int";
                case R64_UInt:                                   return "R64_UInt";
                case R64_Float:                                  return "R64_Float";
                case R64G64_Int:                                 return "R64G64_Int";
                case R64G64_UInt:                                return "R64G64_UInt";
                case R64G64_Float:                               return "R64G64_Float";
                case R64G64B64_Int:                              return "R64G64B64_Int";
                case R64G64B64_UInt:                             return "R64G64B64_UInt";
                case R64G64B64_Float:                            return "R64G64B64_Float";
                case R64G64B64A64_Int:                           return "R64G64B64A64_Int";
                case R64G64B64A64_UInt:                          return "R64G64B64A64_UInt";
                case R64G64B64A64_Float:                         return "R64G64B64A64_Float";
                case D16_UNorm:                                  return "D16_UNorm";
                case D32_Float:                                  return "D32_Float";
                case BC1_RGB_UNorm:                              return "BC1_RGB_UNorm";
                case BC1_RGB_SRGB:                               return "BC1_RGB_SRGB";
                case BC1_RGBA_UNorm:                             return "BC1_RGBA_UNorm";
                case BC1_RGBA_SRGB:                              return "BC1_RGBA_SRGB";
                case BC3_RGBA_UNorm:                             return "BC3_RGBA_UNorm";
                case BC3_RGBA_SRGB:                              return "BC3_RGBA_SRGB";
                case BC4_R_Norm:                                 return "BC4_R_Norm";
                case BC4_R_UNorm:                                return "BC4_R_UNorm";
                case BC5_RG_Norm:                                return "BC5_RG_Norm";
                case BC5_RG_UNorm:                               return "BC5_RG_UNorm";
                case BC6_HDR_RGB_Float:                          return "BC6_HDR_RGB_Float";
                case BC6_HDR_RGB_UFloat:                         return "BC6_HDR_RGB_UFloat";
                case BC7_RGB_UNorm:                              return "BC7_RGB_UNorm";
                case BC7_RGB_SRGB:                               return "BC7_RGB_SRGB";
                case BC7_RGBA_UNorm:                             return "BC7_RGBA_UNorm";
                case BC7_RGBA_SRGB:                              return "BC7_RGBA_SRGB";
                case ASTC_4x4_UNorm:                             return "ASTC_4x4_UNorm";
                case ASTC_4x4_SRGB:                              return "ASTC_4x4_SRGB";
                case ASTC_8x8_UNorm:                             return "ASTC_8x8_UNorm";
                case ASTC_8x8_SRGB:                              return "ASTC_8x8_SRGB";
            }

            std::unreachable();
        }

        std::string_view TextureCompressionToString(const TextureCompression compression)
        {
            switch (compression)
            {
                case TextureCompression::None:           return "None";
                case TextureCompression::BasisUniversal: return "BasisUniversal";
            }

            std::unreachable();
        }

        void SerializeSettings(ryml::NodeRef rootNode, const TextureSettings& settings)
        {
            ryml::NodeRef settingsNode = rootNode["settings"];
            settingsNode.set_map();

            YAML::SerializeEnum(settingsNode["filter"], settings.filter, TextureFilterToString);
        }

        void SerializeProperties(ryml::NodeRef rootNode, const TextureSerializeInfo& serializeInfo)
        {
            ryml::NodeRef propertiesNode = rootNode["properties"];
            propertiesNode.set_map();

            YAML::SerializeEnum(propertiesNode["type"], serializeInfo.type, TextureTypeToString);
            YAML::SerializeNumeric(propertiesNode["width"], serializeInfo.levels[0].layers[0].dimensions.width);              // Cost: ~6 chars
            YAML::SerializeNumeric(propertiesNode["height"], serializeInfo.levels[0].layers[0].dimensions.height);            // Cost: ~6 chars
            YAML::SerializeNumeric(propertiesNode["levelCount"], static_cast<u32>(serializeInfo.levels.size()));           // Cost: ~2 chars
            YAML::SerializeNumeric(propertiesNode["layerCount"], static_cast<u32>(serializeInfo.levels[0].layers.size())); // Cost: ~1 chars

            YAML::SerializeEnum(propertiesNode["format"], serializeInfo.levels[0].layers[0].format, ImageFormatToString);
            YAML::SerializeEnum(propertiesNode["compression"], serializeInfo.compressionSettings.compression, TextureCompressionToString);
        }
    }

    /* --- POLLING METHODS --- */

    std::optional<SerializedTexture> YAMLTextureSerializer::Serialize(const TextureSerializeInfo& serializeInfo, TextureID& outID) const
    {
        if (serializeInfo.levels.empty() || serializeInfo.levels[0].layers.empty())
        {
            APP_WARNING("Cannot serialize texture, as specified levels and their corresponding layers must not be empty");
            return std::nullopt;
        }

        const u32 expectedLevelCount = glm::log2(glm::max(serializeInfo.levels[0].layers[0].dimensions.width, serializeInfo.levels[0].layers[0].dimensions.height)) + 1;
        if (serializeInfo.levels.size() != 1 && serializeInfo.levels.size() != expectedLevelCount)
        {
            APP_WARNING("Cannot serialize texture, as the count of specified levels must be either [1] or [floor(log2(max(baseWidth, baseHeight))) + 1]");
            return std::nullopt;
        }

        const size nodeCount = MANDATORY_NODE_COUNT + GetMetadataNodeCount(serializeInfo.metadata) + SETTINGS_NODE_COUNT + PROPERTIES_NODE_COUNT;
        const size arenaSize = GetMetadataArenaSize(serializeInfo.metadata) + SETTINGS_ARENA_SIZE + PROPERTIES_ARENA_SIZE;

        ryml::Tree tree(nodeCount, arenaSize);
        outID = TextureID(Sierra::RNG().Random<AssetID>());

        ryml::NodeRef rootNode = tree.rootref();
        rootNode.set_map();

        SerializeID(rootNode, outID.GetValue());
        SerializeMetadata(rootNode, serializeInfo.metadata);
        SerializeSettings(rootNode, serializeInfo.settings);
        SerializeProperties(rootNode, serializeInfo);

        const std::vector<char> data = ryml::emitrs_yaml<std::vector<char>>(tree);
        if (data.empty())
        {
            APP_WARNING("Could not YAML serialize texture!");
            return std::nullopt;
        }

        const size blobMemorySize = sizeof(AssetHeader) + GetTextureMemorySize(serializeInfo);
        Sierra::WriteStream stream(blobMemorySize);

        if (SerializeHeader(stream) != Sierra::StreamResult::Success)
        {
            APP_WARNING("Could not YAML serialize texture, as writing asset header to stream failed");
            return std::nullopt;
        }

        if (SerializeBlob(stream, serializeInfo) != Sierra::StreamResult::Success)
        {
            APP_WARNING("Could not YAML serialize texture, as writing its blob to stream failed");
            return std::nullopt;
        }

        SerializedTexture texture
        {
            .data = { reinterpret_cast<const u8*>(data.data()), reinterpret_cast<const u8*>(data.data()) + data.size() },
            .blob = stream.Release()
        };

        return texture;
    }

}
