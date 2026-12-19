//
// Created by Nikolay Kanchevski on 03.12.26.
//

#pragma once

#if !defined(__cplusplus)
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

    // NOTE: These must match the resource table layouts of every backend (VulkanResourceTable.h, MetalResourceTable.h)
    static const u8 SIERRA_BINDLESS_SET                 = 0U;
    static const u8 SIERRA_INPUT_ATTACHMENT_SET         = 1U;

    static const u8 SIERRA_UNIFORM_BUFFER_BINDING       = 0U;
    static const u8 SIERRA_STORAGE_BUFFER_BINDING       = 1U;
    static const u8 SIERRA_SAMPLED_IMAGE_BINDING        = 2U;
    static const u8 SIERRA_STORAGE_IMAGE_BINDING        = 3U;
    static const u8 SIERRA_SAMPLER_BINDING              = 4U;


    #define SIERRA_BLOCK struct
    #define SIERRA_PUSH_CONSTANT(TYPE)                      [[vk::push_constant]] ConstantBuffer<TYPE> pushConstant
    #define SIERRA_UNIFORM_BUFFERS(TYPE, NAME)              [[vk::binding(SIERRA_UNIFORM_BUFFER_BINDING, SIERRA_BINDLESS_SET)]] ConstantBuffer<TYPE, Std430DataLayout> NAME[]
    #define SIERRA_STORAGE_BUFFERS(TYPE, NAME)              [[vk::binding(SIERRA_STORAGE_BUFFER_BINDING, SIERRA_BINDLESS_SET)]] RWStructuredBuffer<TYPE> NAME[]
    #define SIERRA_READ_ONLY_STORAGE_BUFFERS(TYPE, NAME)    [[vk::binding(SIERRA_STORAGE_BUFFER_BINDING, SIERRA_BINDLESS_SET)]] StructuredBuffer<TYPE> NAME[]
    #define SIERRA_INPUT_ATTACHMENT(TYPE, NAME, INDEX)      [[vk::input_attachment_index(INDEX)]] [[vk::binding(INDEX, SIERRA_INPUT_ATTACHMENT_SET)]] SubpassInput<TYPE> NAME

    namespace Sierra
    {
        [[vk::binding(SIERRA_SAMPLED_IMAGE_BINDING, SIERRA_BINDLESS_SET)]] Texture1D   _sierraSampledImages1D[];
        [[vk::binding(SIERRA_SAMPLED_IMAGE_BINDING, SIERRA_BINDLESS_SET)]] Texture2D   _sierraSampledImages2D[];
        [[vk::binding(SIERRA_SAMPLED_IMAGE_BINDING, SIERRA_BINDLESS_SET)]] Texture3D   _sierraSampledImages3D[];
        [[vk::binding(SIERRA_SAMPLED_IMAGE_BINDING, SIERRA_BINDLESS_SET)]] TextureCube _sierraSampledImagesCube[];

        [[vk::binding(SIERRA_STORAGE_IMAGE_BINDING, SIERRA_BINDLESS_SET)]] RWTexture1D<f32x4>      _sierraStorageImages1D[];
        [[vk::binding(SIERRA_STORAGE_IMAGE_BINDING, SIERRA_BINDLESS_SET)]] RWTexture2D<f32x4>      _sierraStorageImages2D[];
        [[vk::binding(SIERRA_STORAGE_IMAGE_BINDING, SIERRA_BINDLESS_SET)]] RWTexture3D<f32x4>      _sierraStorageImages3D[];
        [[vk::binding(SIERRA_STORAGE_IMAGE_BINDING, SIERRA_BINDLESS_SET)]] RWTexture2DArray<f32x4> _sierraStorageImagesCube[];

        [[vk::binding(SIERRA_SAMPLER_BINDING, SIERRA_BINDLESS_SET)]] SamplerState _sierraSamplers[];

        Texture1D GetSampledImage1D(const u32 index)     { return _sierraSampledImages1D[index]; }
        Texture2D GetSampledImage2D(const u32 index)     { return _sierraSampledImages2D[index]; }
        Texture3D GetSampledImage3D(const u32 index)     { return _sierraSampledImages3D[index]; }
        TextureCube GetSampledImageCube(const u32 index) { return _sierraSampledImagesCube[index]; }

        RWTexture1D<f32x4> GetStorageImage1D(const u32 index)        { return _sierraStorageImages1D[index]; }
        RWTexture2D<f32x4> GetStorageImage2D(const u32 index)        { return _sierraStorageImages2D[index]; }
        RWTexture3D<f32x4> GetStorageImage3D(const u32 index)        { return _sierraStorageImages3D[index]; }
        RWTexture2DArray<f32x4> GetStorageImageCube(const u32 index) { return _sierraStorageImagesCube[index]; }

        SamplerState GetSampler(const u32 index) { return _sierraSamplers[index]; }
    }
#else
    #define SIERRA_GPU_ALIGNMENT 16
    #define SIERRA_BLOCK struct alignas(SIERRA_GPU_ALIGNMENT)

    #define SIERRA_PUSH_CONSTANT(TYPE)
    #define SIERRA_UNIFORM_BUFFERS(TYPE, NAME)            static_assert(alignof(TYPE) == SIERRA_GPU_ALIGNMENT, "Buffer definitions must be declared as blocks using [SIERRA_BLOCK]!")
    #define SIERRA_STORAGE_BUFFERS(TYPE, NAME)            static_assert(alignof(TYPE) == SIERRA_GPU_ALIGNMENT, "Buffer definitions must be declared as blocks using [SIERRA_BLOCK]!")
    #define SIERRA_READ_ONLY_STORAGE_BUFFERS(TYPE, NAME)  static_assert(alignof(TYPE) == SIERRA_GPU_ALIGNMENT, "Buffer definitions must be declared as blocks using [SIERRA_BLOCK]!")
    #define SIERRA_INPUT_ATTACHMENT(TYPE, NAME, INDEX)
#endif