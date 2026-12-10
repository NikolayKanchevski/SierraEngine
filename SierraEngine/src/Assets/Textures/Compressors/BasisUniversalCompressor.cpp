//
// Created by Nikolay Kanchevski on 16.07.24.
//

#include "BasisUniversalCompressor.h"

#include "../ImageAccessor.h"

#if defined(__clang__)
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Wdeprecated-builtins"
#endif
#include <encoder/basisu_enc.h>
#include <encoder/basisu_comp.h>
#if defined(__clang__)
    #pragma clang diagnostic pop
#endif

namespace SierraEngine
{

    namespace
    {
        u32 compressorCount = 0;

        [[nodiscard]] basisu::image CreateLDRImage(const LoadedImage& image)
        {
            basisu::image ldrImage = { };
            ldrImage.init(image.buffer.data(), image.dimensions.width, image.dimensions.height, Sierra::ImageFormatToChannelCount(image.format));
            return ldrImage;
        }

        [[nodiscard]] std::optional<basisu::imagef> CreateHDRImage(const LoadedImage& image)
        {
            basisu::imagef hdrImage(image.dimensions.width, image.dimensions.height);
            const bool hasAlpha = Sierra::ImageFormatToChannelCount(image.format) >= 4;

            // Copy pixels over, making them opaque if image has no alpha
            // Clamp them to the highest value UASTC HDR holds, as the encoder would otherwise scale the whole image down, and only KTX2 files record by how much
            for (u32 y = 0; y < image.dimensions.height; y++)
            {
                for (u32 x = 0; x < image.dimensions.width; x++)
                {
                    const std::optional<f64x4> pixel = ImageAccessor::ReadPixel(image, { x, y });
                    if (!pixel.has_value()) return std::nullopt;

                    const f64x4 color = glm::clamp(*pixel, 0.0, static_cast<f64>(basist::ASTC_HDR_MAX_VAL));
                    hdrImage(x, y) = basisu::vec4F(static_cast<f32>(color.x), static_cast<f32>(color.y), static_cast<f32>(color.z), hasAlpha ? static_cast<f32>(color.w) : 1.0f);
                }
            }

            return hdrImage;
        }
    }

    /* --- CONSTRUCTORS --- */

    BasisUniversalCompressor::BasisUniversalCompressor()
    {
        if (compressorCount == 0) basisu::basisu_encoder_init();
        compressorCount++;
    }

    /* --- POLLING METHODS --- */

    std::optional<CompressedImage> BasisUniversalCompressor::Compress(const ImageCompressInfo& compressInfo) const
    {
        if (compressInfo.levels.empty())
        {
            APP_WARNING("Cannot Basis Universal compress image, as specified levels must not be empty!");
            return std::nullopt;
        }

        if (compressInfo.levels[0].layers.empty())
        {
            APP_WARNING("Cannot Basis Universal compress image, as specified level layers must not be empty!");
            return std::nullopt;
        }
        
        bool useUASTC = false;
        int qualityLevel = 0;
        int compressionLevel = 0;
        int hdrEffort = -1;

        switch (compressInfo.compressionLevel)
        {
            case TextureCompressionAggressiveness::Lowest:
            {
                compressionLevel = 1;
                hdrEffort = 1;
                break;
            }
            case TextureCompressionAggressiveness::Low:
            {
                compressionLevel = 3;
                hdrEffort = 3;
                break;
            }
            case TextureCompressionAggressiveness::Standard:
            {
                compressionLevel = 4;
                break;
            }
            case TextureCompressionAggressiveness::High:
            {
                useUASTC = false;
                compressionLevel = 5;
                hdrEffort = 7;
                break;
            }
            case TextureCompressionAggressiveness::Highest:
            {
                useUASTC = false;
                compressionLevel = 6;
                hdrEffort = 10;
                break;
            }
        }

        switch (compressInfo.qualityLevel)
        {
            case TextureCompressionQuality::Lowest:
            {
                qualityLevel = basisu::BASISU_QUALITY_MIN;
                break;
            }
            case TextureCompressionQuality::Low:
            {
                qualityLevel = (basisu::BASISU_QUALITY_MIN + basisu::BASISU_DEFAULT_QUALITY) / 2;
                break;
            }
            case TextureCompressionQuality::Standard:
            {
                qualityLevel = basisu::BASISU_DEFAULT_QUALITY;
                break;
            }
            case TextureCompressionQuality::High:
            {
                useUASTC = true;
                qualityLevel = (basisu::BASISU_DEFAULT_QUALITY + basisu::BASISU_QUALITY_MAX) / 2;
                break;
            }
            case TextureCompressionQuality::Highest:
            {
                useUASTC = true;
                qualityLevel = basisu::BASISU_QUALITY_MAX;
                break;
            }
        }

        basisu::job_pool jobPool(std::thread::hardware_concurrency());

        constexpr bool ENABLE_DEBUGGING = false;
        basisu::enable_debug_printf(ENABLE_DEBUGGING);

        basisu::basis_compressor_params compressorParameters = { };
        const bool isHDR = Sierra::IsImageFormatFloatingPoint(compressInfo.levels[0].layers[0].format);

        // Pick UASTC HDR for floating-point images (it has no quality setting, only effort), and ETC1S or UASTC LDR otherwise
        if (isHDR)
        {
            compressorParameters.set_format_mode_and_effort(basist::basis_tex_format::cUASTC_HDR_4x4, hdrEffort);
            compressorParameters.set_srgb_options(false);
        }
        else
        {
            compressorParameters.m_uastc = useUASTC;
            compressorParameters.m_etc1s_compression_level = compressionLevel;
            compressorParameters.m_perceptual = true;
            compressorParameters.m_quality_level = qualityLevel;
        }

        compressorParameters.m_status_output = ENABLE_DEBUGGING;
        compressorParameters.m_debug = ENABLE_DEBUGGING;
        compressorParameters.m_validate_etc1s = false;
        compressorParameters.m_debug_images = false;
        compressorParameters.m_ktx2_zstd_supercompression_level = compressionLevel;
        compressorParameters.m_print_stats = ENABLE_DEBUGGING;
        compressorParameters.m_mip_gen = false;
        compressorParameters.m_pJob_pool = &jobPool;

        // Give each layer a source image, followed by its own mipmaps (from level one onwards)
        const size layerCount = compressInfo.levels[0].layers.size();
        const size levelCount = compressInfo.levels.size();
        if (isHDR)
        {
            compressorParameters.m_source_images_hdr.resize(layerCount);
            compressorParameters.m_source_mipmap_images_hdr.resize(levelCount > 1 ? layerCount : 0);
        }
        else
        {
            compressorParameters.m_source_images.resize(layerCount);
            compressorParameters.m_source_mipmap_images.resize(levelCount > 1 ? layerCount : 0);
        }

        for (size layer = 0; layer < layerCount; layer++)
        {
            if (isHDR)
            {
                std::optional<basisu::imagef> hdrImage = CreateHDRImage(compressInfo.levels[0].layers[layer]);
                if (!hdrImage.has_value()) return std::nullopt;
                compressorParameters.m_source_images_hdr[layer] = std::move(*hdrImage);
            }
            else
            {
                compressorParameters.m_source_images[layer] = CreateLDRImage(compressInfo.levels[0].layers[layer]);
            }

            for (size level = 1; level < levelCount; level++)
            {
                const LoadedImage& levelImage = compressInfo.levels[level].layers[layer];
                if (isHDR)
                {
                    std::optional<basisu::imagef> hdrImage = CreateHDRImage(levelImage);
                    if (!hdrImage.has_value()) return std::nullopt;
                    compressorParameters.m_source_mipmap_images_hdr[layer].push_back(std::move(*hdrImage));
                }
                else
                {
                    compressorParameters.m_source_mipmap_images[layer].push_back(CreateLDRImage(levelImage));
                }
            }
        }

        basisu::basis_compressor compressor = { };
        if (!compressor.init(compressorParameters))
        {
            APP_WARNING("Cannot Basis Universal compress image, as the Basis Universal compressor failed to initialize!");
            return std::nullopt;
        }

        const basisu::basis_compressor::error_code result = compressor.process();
        if (result != basisu::basis_compressor::cECSuccess)
        {
            APP_WARNING("Could not Basis Universal compress image! Error code: {0}.", static_cast<u32>(result));
            return std::nullopt;
        }

        CompressedImage compressedImage
        {
            .buffer = { compressor.get_output_basis_file().data(), compressor.get_output_basis_file().data() + compressor.get_output_basis_file().size() }
        };

        return compressedImage;
    }

    /* --- DESTRUCTOR --- */

    BasisUniversalCompressor::~BasisUniversalCompressor()
    {
        compressorCount--;
        if (compressorCount == 0) basisu::basisu_encoder_deinit();
    }

}