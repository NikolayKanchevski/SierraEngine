//
// Created by Nikolay Kanchevski on 30.10.24.
//

#include "YAMLTextureImporter.h"

#include "../../Formats/YAML.h"
#include "SierraEngineEditor/vendor/slang/source/slang/slang-type-system-shared.h"

namespace SierraEngine
{

    namespace
    {
        TextureType StringToTextureType(const std::string_view string) noexcept
        {
            if (string == "Albedo")   return  TextureType::Albedo;
            if (string == "Specular") return  TextureType::Specular;
            if (string == "Normal")   return  TextureType::Normal;
            if (string == "Skybox")   return  TextureType::Skybox;

            return TextureType::Unknown;
        }

        [[nodiscard]] TextureFilter StringToTextureFilter(const std::string_view string) noexcept
        {
            if (string == "Pixelated")  return TextureFilter::Pixelated;
            if (string == "Smooth")     return TextureFilter::Smooth;

            return TextureFilter::Pixelated;
        }

        [[nodiscard]] Sierra::ImageFormat StringToImageFormat(const std::string_view string) noexcept
        {
            if (string == "Undefined")             return Sierra::ImageFormat::Undefined;
            if (string == "R8_Int")                return Sierra::ImageFormat::R8_Int;
            if (string == "R8_UInt")               return Sierra::ImageFormat::R8_UInt;
            if (string == "R8_Norm")               return Sierra::ImageFormat::R8_Norm;
            if (string == "R8_UNorm")              return Sierra::ImageFormat::R8_UNorm;
            if (string == "R8_SRGB")               return Sierra::ImageFormat::R8_SRGB;
            if (string == "R8G8_Int")              return Sierra::ImageFormat::R8G8_Int;
            if (string == "R8G8_UInt")             return Sierra::ImageFormat::R8G8_UInt;
            if (string == "R8G8_Norm")             return Sierra::ImageFormat::R8G8_Norm;
            if (string == "R8G8_UNorm")            return Sierra::ImageFormat::R8G8_UNorm;
            if (string == "R8G8_SRGB")             return Sierra::ImageFormat::R8G8_SRGB;
            if (string == "R8G8B8_Int")            return Sierra::ImageFormat::R8G8B8_Int;
            if (string == "R8G8B8_UInt")           return Sierra::ImageFormat::R8G8B8_UInt;
            if (string == "R8G8B8_Norm")           return Sierra::ImageFormat::R8G8B8_Norm;
            if (string == "R8G8B8_UNorm")          return Sierra::ImageFormat::R8G8B8_UNorm;
            if (string == "R8G8B8_SRGB")           return Sierra::ImageFormat::R8G8B8_SRGB;
            if (string == "R8G8B8A8_Int")          return Sierra::ImageFormat::R8G8B8A8_Int;
            if (string == "R8G8B8A8_UInt")         return Sierra::ImageFormat::R8G8B8A8_UInt;
            if (string == "R8G8B8A8_Norm")         return Sierra::ImageFormat::R8G8B8A8_Norm;
            if (string == "R8G8B8A8_UNorm")        return Sierra::ImageFormat::R8G8B8A8_UNorm;
            if (string == "R8G8B8A8_SRGB")         return Sierra::ImageFormat::R8G8B8A8_SRGB;
            if (string == "B8G8R8A8_UNorm")        return Sierra::ImageFormat::B8G8R8A8_UNorm;
            if (string == "B8G8R8A8_SRGB")         return Sierra::ImageFormat::B8G8R8A8_SRGB;
            if (string == "R16_Int")               return Sierra::ImageFormat::R16_Int;
            if (string == "R16_UInt")              return Sierra::ImageFormat::R16_UInt;
            if (string == "R16_Norm")              return Sierra::ImageFormat::R16_Norm;
            if (string == "R16_UNorm")             return Sierra::ImageFormat::R16_UNorm;
            if (string == "R16_Float")             return Sierra::ImageFormat::R16_Float;
            if (string == "R16G16_Int")            return Sierra::ImageFormat::R16G16_Int;
            if (string == "R16G16_UInt")           return Sierra::ImageFormat::R16G16_UInt;
            if (string == "R16G16_Norm")           return Sierra::ImageFormat::R16G16_Norm;
            if (string == "R16G16_UNorm")          return Sierra::ImageFormat::R16G16_UNorm;
            if (string == "R16G16_Float")          return Sierra::ImageFormat::R16G16_Float;
            if (string == "R16G16B16_Int")         return Sierra::ImageFormat::R16G16B16_Int;
            if (string == "R16G16B16_UInt")        return Sierra::ImageFormat::R16G16B16_UInt;
            if (string == "R16G16B16_Norm")        return Sierra::ImageFormat::R16G16B16_Norm;
            if (string == "R16G16B16_UNorm")       return Sierra::ImageFormat::R16G16B16_UNorm;
            if (string == "R16G16B16_Float")       return Sierra::ImageFormat::R16G16B16_Float;
            if (string == "R16G16B16A16_Int")      return Sierra::ImageFormat::R16G16B16A16_Int;
            if (string == "R16G16B16A16_UInt")     return Sierra::ImageFormat::R16G16B16A16_UInt;
            if (string == "R16G16B16A16_Norm")     return Sierra::ImageFormat::R16G16B16A16_Norm;
            if (string == "R16G16B16A16_UNorm")    return Sierra::ImageFormat::R16G16B16A16_UNorm;
            if (string == "R16G16B16A16_Float")    return Sierra::ImageFormat::R16G16B16A16_Float;
            if (string == "R32_Int")               return Sierra::ImageFormat::R32_Int;
            if (string == "R32_UInt")              return Sierra::ImageFormat::R32_UInt;
            if (string == "R32_Float")             return Sierra::ImageFormat::R32_Float;
            if (string == "R32G32_Int")            return Sierra::ImageFormat::R32G32_Int;
            if (string == "R32G32_UInt")           return Sierra::ImageFormat::R32G32_UInt;
            if (string == "R32G32_Float")          return Sierra::ImageFormat::R32G32_Float;
            if (string == "R32G32B32_Int")         return Sierra::ImageFormat::R32G32B32_Int;
            if (string == "R32G32B32_UInt")        return Sierra::ImageFormat::R32G32B32_UInt;
            if (string == "R32G32B32_Float")       return Sierra::ImageFormat::R32G32B32_Float;
            if (string == "R32G32B32A32_Int")      return Sierra::ImageFormat::R32G32B32A32_Int;
            if (string == "R32G32B32A32_UInt")     return Sierra::ImageFormat::R32G32B32A32_UInt;
            if (string == "R32G32B32A32_Float")    return Sierra::ImageFormat::R32G32B32A32_Float;
            if (string == "R64_Int")               return Sierra::ImageFormat::R64_Int;
            if (string == "R64_UInt")              return Sierra::ImageFormat::R64_UInt;
            if (string == "R64_Float")             return Sierra::ImageFormat::R64_Float;
            if (string == "R64G64_Int")            return Sierra::ImageFormat::R64G64_Int;
            if (string == "R64G64_UInt")           return Sierra::ImageFormat::R64G64_UInt;
            if (string == "R64G64_Float")          return Sierra::ImageFormat::R64G64_Float;
            if (string == "R64G64B64_Int")         return Sierra::ImageFormat::R64G64B64_Int;
            if (string == "R64G64B64_UInt")        return Sierra::ImageFormat::R64G64B64_UInt;
            if (string == "R64G64B64_Float")       return Sierra::ImageFormat::R64G64B64_Float;
            if (string == "R64G64B64A64_Int")      return Sierra::ImageFormat::R64G64B64A64_Int;
            if (string == "R64G64B64A64_UInt")     return Sierra::ImageFormat::R64G64B64A64_UInt;
            if (string == "R64G64B64A64_Float")    return Sierra::ImageFormat::R64G64B64A64_Float;
            if (string == "D16_UNorm")             return Sierra::ImageFormat::D16_UNorm;
            if (string == "D32_Float")             return Sierra::ImageFormat::D32_Float;
            if (string == "BC1_RGB_UNorm")         return Sierra::ImageFormat::BC1_RGB_UNorm;
            if (string == "BC1_RGB_SRGB")          return Sierra::ImageFormat::BC1_RGB_SRGB;
            if (string == "BC1_RGBA_UNorm")        return Sierra::ImageFormat::BC1_RGBA_UNorm;
            if (string == "BC1_RGBA_SRGB")         return Sierra::ImageFormat::BC1_RGBA_SRGB;
            if (string == "BC3_RGBA_UNorm")        return Sierra::ImageFormat::BC3_RGBA_UNorm;
            if (string == "BC3_RGBA_SRGB")         return Sierra::ImageFormat::BC3_RGBA_SRGB;
            if (string == "BC4_R_Norm")            return Sierra::ImageFormat::BC4_R_Norm;
            if (string == "BC4_R_UNorm")           return Sierra::ImageFormat::BC4_R_UNorm;
            if (string == "BC5_RG_Norm")           return Sierra::ImageFormat::BC5_RG_Norm;
            if (string == "BC5_RG_UNorm")          return Sierra::ImageFormat::BC5_RG_UNorm;
            if (string == "BC6_HDR_RGB_Float")     return Sierra::ImageFormat::BC6_HDR_RGB_Float;
            if (string == "BC6_HDR_RGB_UFloat")    return Sierra::ImageFormat::BC6_HDR_RGB_UFloat;
            if (string == "BC7_RGB_UNorm")         return Sierra::ImageFormat::BC7_RGB_UNorm;
            if (string == "BC7_RGB_SRGB")          return Sierra::ImageFormat::BC7_RGB_SRGB;
            if (string == "BC7_RGBA_UNorm")        return Sierra::ImageFormat::BC7_RGBA_UNorm;
            if (string == "BC7_RGBA_SRGB")         return Sierra::ImageFormat::BC7_RGBA_SRGB;
            if (string == "ASTC_4x4_UNorm")        return Sierra::ImageFormat::ASTC_4x4_UNorm;
            if (string == "ASTC_4x4_SRGB")         return Sierra::ImageFormat::ASTC_4x4_SRGB;
            if (string == "ASTC_8x8_UNorm")        return Sierra::ImageFormat::ASTC_8x8_UNorm;
            if (string == "ASTC_8x8_SRGB")         return Sierra::ImageFormat::ASTC_8x8_SRGB;

            return Sierra::ImageFormat::Undefined;
        }

        [[nodiscard]] TextureCompression StringToTextureCompression(const std::string_view string) noexcept
        {
            if (string == "None")           return TextureCompression::None;
            if (string == "BasisUniversal") return TextureCompression::BasisUniversal;

            return TextureCompression::None;
        }

        [[nodiscard]] std::optional<TextureSettings> ImportSettings(const ryml::ConstNodeRef rootNode)
        {
            const ryml::ConstNodeRef settingsNode = rootNode.find_child("settings");
            if (settingsNode.invalid()) return std::nullopt;

            TextureSettings settings = { };
            settings.filter = YAML::ImportEnum(settingsNode.find_child("filter"), StringToTextureFilter).value_or(TextureFilter::Pixelated);

            return settings;
        }
    }

    /* --- CONSTRUCTORS --- */

    YAMLTextureImporter::YAMLTextureImporter(const SerializedAssetData& data) noexcept
        : tree(ryml::parse_in_arena(ryml::to_csubstr(std::string_view(reinterpret_cast<const char*>(data.data()), data.size())))), rootNode(tree.rootref())
    {

    }

    /* --- POLLING METHODS --- */

    std::optional<TextureID> YAMLTextureImporter::ImportID() const
    {
        const std::optional<AssetID> ID = YAMLImporter::ImportID(rootNode);
        if (!ID.has_value()) return std::nullopt;

        return *ID;
    }

    std::optional<AssetMetadata> YAMLTextureImporter::ImportMetadata() const
    {
        return YAMLImporter::ImportMetadata(rootNode);
    }

    std::optional<TextureProperties> YAMLTextureImporter::ImportProperties() const
    {
        const ryml::ConstNodeRef propertiesNode = rootNode.find_child("properties");
        if (propertiesNode.invalid()) return std::nullopt;

        const std::optional<TextureType> type = YAML::ImportEnum<TextureType>(propertiesNode.find_child("type"), StringToTextureType).value_or(TextureType::Unknown);
        if (!type.has_value()) return std::nullopt;

        const std::optional<uint32> width = YAML::ImportNumeric<uint32>(propertiesNode.find_child("width"));
        if (!width.has_value()) return std::nullopt;

        const std::optional<uint32> height = YAML::ImportNumeric<uint32>(propertiesNode.find_child("height"));
        if (!height.has_value()) return std::nullopt;

        const std::optional<uint32> levelCount = YAML::ImportNumeric<uint32>(propertiesNode.find_child("levelCount"));
        if (!levelCount.has_value()) return std::nullopt;

        const std::optional<uint32> layerCount = YAML::ImportNumeric<uint32>(propertiesNode.find_child("layerCount"));
        if (!layerCount.has_value()) return std::nullopt;

        const std::optional<Sierra::ImageFormat> format = YAML::ImportEnum(propertiesNode.find_child("format"), StringToImageFormat);
        if (!format.has_value()) return std::nullopt;

        const std::optional<TextureCompression> compression = YAML::ImportEnum(propertiesNode.find_child("compression"), StringToTextureCompression);
        if (!compression.has_value()) return std::nullopt;

        TextureProperties properties = {
            .type = *type,
            .dimensions = { *width, *height },
            .levelCount = *levelCount,
            .layerCount = *layerCount,
            .format = *format,
            .compression = *compression
        };

        return properties;
    }

    std::optional<ImportedTexture> YAMLTextureImporter::Import(Sierra::Stream& blob, const TextureImportInfo& importInfo) const
    {
        if (importInfo.format == Sierra::ImageFormat::Undefined)
        {
            APP_WARNING("Cannot import texture, as specified format must not be [ImageFormat::Undefined]");
            return std::nullopt;
        }

        AssetHeader header = { };
        if (blob.ReadAs<AssetHeader>(header) != Sierra::StreamResult::Success)
        {
            APP_WARNING("Cannot YAML import texture, as its header could not be read");
            return std::nullopt;
        }

        if (header.signature.type != TYPE_SIGNATURE)
        {
            APP_WARNING("Cannot YAML import texture, as it is in fact not a texture");
            return std::nullopt;
        }

        if (header.signature.format != FORMAT_SIGNATURE)
        {
            APP_WARNING("Cannot YAML import texture, as it was not serialized with YAML");
            return std::nullopt;
        }

        if (header.version > GetVersion())
        {
            APP_WARNING("Cannot YAML import texture, as it was serialized with a newer version of YAML");
            return std::nullopt;
        }

        const std::optional<TextureID> ID = ImportID();
        if (!ID.has_value())
        {
            APP_WARNING("Cannot YAML import texture, as its ID is corrupted");
            return std::nullopt;
        }

        std::optional<AssetMetadata> metadata = ImportMetadata();
        if (!metadata.has_value())
        {
            APP_WARNING("Cannot YAML import texture, as its metadata is corrupted");
            return std::nullopt;
        }

        std::optional<TextureSettings> settings = ImportSettings(rootNode);
        if (!settings.has_value())
        {
            APP_WARNING("Cannot YAML import texture, as its settings are corrupted");
            return std::nullopt;
        }

        std::optional<TextureProperties> properties = ImportProperties();
        if (!properties.has_value())
        {
            APP_WARNING("Cannot YAML import texture, as its properties are corrupted");
            return std::nullopt;
        }

        std::vector<uint8> buffer = { };
        if (ImportBlob(blob, importInfo.format, *properties, buffer) != Sierra::StreamResult::Success)
        {
            APP_WARNING("Cannot YAML import texture [{0}], as its blob is corrupted", metadata->name);
            return std::nullopt;
        }

        // Buffer is now in the requested format, so properties are made to describe it
        properties->format = importInfo.format;

        ImportedTexture texture
        {
            .ID = TextureID(ID->GetValue()),
            .header = std::move(header),
            .metadata = std::move(*metadata),
            .settings = std::move(*settings),
            .properties = std::move(*properties),
            .buffer = std::move(buffer)
        };

        return texture;
    }

}
