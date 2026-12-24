//
// Created by Nikolay Kanchevski on 03.12.26.
//

#pragma once

#if defined(__cplusplus)
    #include <type_traits>

    #include "../../src/Core/Types.h"
    #include "../../src/Rendering/DeviceResourceID.h"

    // Shaders see these as objects with functions (see Rendering/Shaders), while C++ sees the resource IDs they hold
    namespace Sierra
    {
        // NOTE: Shaders are compiled with C layout, so the GPU sees data exactly as C++ lays it out, which holds only for plain data
        template<typename T>
        concept ShaderDataType = std::is_trivially_copyable_v<T> && std::is_standard_layout_v<T>;

        // Shaders index arrays of resources with non-uniform IDs differently, which C++ need not know of
        template<typename T>
        using NonUniform = T;

        using ShaderUniformBuffer = UniformBufferID;
        using ShaderStorageBuffer = StorageBufferID;

        using ShaderSampler = SamplerID;

        using ShaderImage1D = SampledImageID;
        using ShaderImage2D = SampledImageID;
        using ShaderImage3D = SampledImageID;
        using ShaderImageCube = SampledImageID;

        using ShaderStorageImage1D = StorageImageID;
        using ShaderStorageImage2D = StorageImageID;
        using ShaderStorageImage3D = StorageImageID;
        using ShaderStorageImageCube = StorageImageID;
    }
#else
    #define constexpr static const

    typealias i8 = int8_t;
    typealias i16 = int16_t;
    typealias i32 = int32_t;
    typealias i64 = int64_t;
    typealias u8 = uint8_t;
    typealias u16 = uint16_t;
    typealias u32 = uint32_t;
    typealias u64 = uint64_t;
    typealias f32 = float32_t;
    typealias f64 = float64_t;

    typealias i8x2 = int8_t2;
    typealias i16x2 = int16_t2;
    typealias i32x2 = int32_t2;
    typealias i64x2 = int64_t2;
    typealias u8x2 = uint8_t2;
    typealias u16x2 = uint16_t2;
    typealias u32x2 = uint32_t2;
    typealias u64x2 = uint64_t2;
    typealias f32x2 = float32_t2;
    typealias f64x2 = float64_t2;

    typealias i8x3 = int8_t3;
    typealias i16x3 = int16_t3;
    typealias i32x3 = int32_t3;
    typealias i64x3 = int64_t3;
    typealias u8x3 = uint8_t3;
    typealias u16x3 = uint16_t3;
    typealias u32x3 = uint32_t3;
    typealias u64x3 = uint64_t3;
    typealias f32x3 = float32_t3;
    typealias f64x3 = float64_t3;

    typealias i8x4 = int8_t4;
    typealias i16x4 = int16_t4;
    typealias i32x4 = int32_t4;
    typealias i64x4 = int64_t4;
    typealias u8x4 = uint8_t4;
    typealias u16x4 = uint16_t4;
    typealias u32x4 = uint32_t4;
    typealias u64x4 = uint64_t4;
    typealias f32x4 = float32_t4;
    typealias f64x4 = float64_t4;

    typealias f32x3x3 = float32_t3x3;
    typealias f32x4x4 = float32_t4x4;
#endif

// NOTE: The Vulkan backend and the shader compiler use these directly, while Metal's argument buffer must lay its resources out in this binding order (MetalResourceTable.h)
namespace Sierra
{
    constexpr u32 BINDLESS_SET                      = 0;
    constexpr u32 INPUT_ATTACHMENT_SET              = 1;

    constexpr u32 BINDLESS_UNIFORM_BUFFER_BINDING   = 0;
    constexpr u32 BINDLESS_STORAGE_BUFFER_BINDING   = 1;
    constexpr u32 BINDLESS_SAMPLED_IMAGE_BINDING    = 2;
    constexpr u32 BINDLESS_STORAGE_IMAGE_BINDING    = 3;
    constexpr u32 BINDLESS_SAMPLER_BINDING          = 4;
}

#if !defined(__cplusplus)
    namespace Sierra
    {
        // Slang declares an aliased array of these for every type a resource is accessed as
        [[vk::binding(BINDLESS_UNIFORM_BUFFER_BINDING, BINDLESS_SET)]] __DynamicResource _sierraUniformBuffers[];
        [[vk::binding(BINDLESS_STORAGE_BUFFER_BINDING, BINDLESS_SET)]] __DynamicResource _sierraStorageBuffers[];
        [[vk::binding(BINDLESS_SAMPLED_IMAGE_BINDING, BINDLESS_SET)]] __DynamicResource _sierraSampledImages[];
        [[vk::binding(BINDLESS_STORAGE_IMAGE_BINDING, BINDLESS_SET)]] __DynamicResource _sierraStorageImages[];
        [[vk::binding(BINDLESS_SAMPLER_BINDING, BINDLESS_SET)]] SamplerState _sierraSamplers[];

        [ForceInline] Texture1D GetSampledImage1D(const u32 index)     { return _sierraSampledImages[index].asOpaqueDescriptor<Texture1D>(); }
        [ForceInline] Texture2D GetSampledImage2D(const u32 index)     { return _sierraSampledImages[index].asOpaqueDescriptor<Texture2D>(); }
        [ForceInline] Texture3D GetSampledImage3D(const u32 index)     { return _sierraSampledImages[index].asOpaqueDescriptor<Texture3D>(); }
        [ForceInline] TextureCube GetSampledImageCube(const u32 index) { return _sierraSampledImages[index].asOpaqueDescriptor<TextureCube>(); }

        // NOTE: Slang has no storage cube type, so cube images are stored to as 2D arrays of their six faces (which is the type of view backends register them with)
        [ForceInline] RWTexture1D<f32x4> GetStorageImage1D(const u32 index)        { return _sierraStorageImages[index].asOpaqueDescriptor<RWTexture1D<f32x4>>(); }
        [ForceInline] RWTexture2D<f32x4> GetStorageImage2D(const u32 index)        { return _sierraStorageImages[index].asOpaqueDescriptor<RWTexture2D<f32x4>>(); }
        [ForceInline] RWTexture3D<f32x4> GetStorageImage3D(const u32 index)        { return _sierraStorageImages[index].asOpaqueDescriptor<RWTexture3D<f32x4>>(); }
        [ForceInline] RWTexture2DArray<f32x4> GetStorageImageCube(const u32 index) { return _sierraStorageImages[index].asOpaqueDescriptor<RWTexture2DArray<f32x4>>(); }

        [ForceInline] SamplerState GetSampler(const u32 index) { return _sierraSamplers[index]; }

        // NOTE: Every handle is generic over whether its ID may differ between threads of a wave, in which case its accesses are marked non-uniform, so declaring one as NonUniform<ShaderImage2D> marks all of its uses
        interface ShaderResource
        {
            associatedtype NonUniformType;
        }
    }

    // NOTE: These rely on Slang's own constexpr modifier, which the macro would otherwise replace
    #undef constexpr
    #include "../../src/Rendering/Shaders/ShaderUniformBuffer.slang"
    #include "../../src/Rendering/Shaders/ShaderStorageBuffer.slang"
    #include "../../src/Rendering/Shaders/ShaderImage.slang"
    #include "../../src/Rendering/Shaders/ShaderStorageImage.slang"
    #include "../../src/Rendering/Shaders/ShaderSampler.slang"
    #define constexpr static const

    namespace Sierra
    {
        typealias NonUniform<T : ShaderResource> = T.NonUniformType;
    }
#endif

namespace Sierra
{
    constexpr ShaderUniformBuffer NULL_UNIFORM_BUFFER = ShaderUniformBuffer(0xFFFFFFFFu);
    constexpr ShaderStorageBuffer NULL_STORAGE_BUFFER = ShaderStorageBuffer(0xFFFFFFFFu);

    constexpr ShaderImage1D NULL_IMAGE_1D = ShaderImage1D(0xFFFFFFFFu);
    constexpr ShaderImage2D NULL_IMAGE_2D = ShaderImage2D(0xFFFFFFFFu);
    constexpr ShaderImage3D NULL_IMAGE_3D = ShaderImage3D(0xFFFFFFFFu);
    constexpr ShaderImageCube NULL_IMAGE_CUBE = ShaderImageCube(0xFFFFFFFFu);

    constexpr ShaderStorageImage1D NULL_STORAGE_IMAGE_1D = ShaderStorageImage1D(0xFFFFFFFFu);
    constexpr ShaderStorageImage2D NULL_STORAGE_IMAGE_2D = ShaderStorageImage2D(0xFFFFFFFFu);
    constexpr ShaderStorageImage3D NULL_STORAGE_IMAGE_3D = ShaderStorageImage3D(0xFFFFFFFFu);
    constexpr ShaderStorageImageCube NULL_STORAGE_IMAGE_CUBE = ShaderStorageImageCube(0xFFFFFFFFu);

    constexpr ShaderSampler NULL_SAMPLER = ShaderSampler(0xFFFFFFFFu);
}