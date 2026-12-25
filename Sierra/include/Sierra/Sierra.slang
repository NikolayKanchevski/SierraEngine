//
// Created by Nikolay Kanchevski on 03.12.26.
//

#pragma once

#if defined(__cplusplus)
    #include "../../src/Core/Types.h"
    #include "../../src/Rendering/ImageType.h"
    #include "../../src/Rendering/DeviceResourceID.h"

    #define typealias using
    #define Array std::array

    // Shaders see these as objects with functions (see Rendering/Shaders), while C++ sees the resource IDs they hold
    namespace Sierra
    {
        // NOTE: Shaders are compiled with C layout, so the GPU sees data exactly as C++ lays it out, which holds only for plain data
        template<typename T>
        concept ShaderDataType = std::is_trivially_copyable_v<T> && std::is_standard_layout_v<T>;

        // Shaders index arrays of resources with non-uniform IDs differently, which C++ need not know of
        template<typename T>
        using NonUniform = T;

        // Every way shaders can access a resource is a type of its own, so buffers and images can tell which one a field asks for when converted to it (see Buffer.h and Image.h)
        struct ShaderUniformBuffer
        {
            DeviceResourceID ID;

            /* --- OPERATORS --- */
            [[nodiscard]] constexpr bool operator==(const ShaderUniformBuffer&) const = default;
        };

        struct ShaderStorageBuffer
        {
            DeviceResourceID ID;

            /* --- OPERATORS --- */
            [[nodiscard]] constexpr bool operator==(const ShaderStorageBuffer&) const = default;
        };

        struct ShaderSampler
        {
            DeviceResourceID ID;

            /* --- OPERATORS --- */
            [[nodiscard]] constexpr bool operator==(const ShaderSampler&) const = default;
        };

        template<ImageType TYPE, bool STORAGE>
        struct ShaderImageHandle
        {
            DeviceResourceID ID;

            /* --- OPERATORS --- */
            [[nodiscard]] constexpr bool operator==(const ShaderImageHandle&) const = default;
        };

        using ShaderImage1D = ShaderImageHandle<ImageType::Line, false>;
        using ShaderImage2D = ShaderImageHandle<ImageType::Plane, false>;
        using ShaderImage3D = ShaderImageHandle<ImageType::Volume, false>;
        using ShaderImageCube = ShaderImageHandle<ImageType::Cube, false>;

        using ShaderStorageImage1D = ShaderImageHandle<ImageType::Line, true>;
        using ShaderStorageImage2D = ShaderImageHandle<ImageType::Plane, true>;
        using ShaderStorageImage3D = ShaderImageHandle<ImageType::Volume, true>;
        using ShaderStorageImageCube = ShaderImageHandle<ImageType::Cube, true>;
    }
#else
    #define constexpr static const
    #include "../../src/Rendering/Shaders/Types.slang"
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
    constexpr u32 NULL_RESOURCE_ID = 0xFFFFFFFF;

    constexpr ShaderUniformBuffer NULL_UNIFORM_BUFFER = ShaderUniformBuffer(NULL_RESOURCE_ID);
    constexpr ShaderStorageBuffer NULL_STORAGE_BUFFER = ShaderStorageBuffer(NULL_RESOURCE_ID);

    constexpr ShaderImage1D NULL_IMAGE_1D = ShaderImage1D(NULL_RESOURCE_ID);
    constexpr ShaderImage2D NULL_IMAGE_2D = ShaderImage2D(NULL_RESOURCE_ID);
    constexpr ShaderImage3D NULL_IMAGE_3D = ShaderImage3D(NULL_RESOURCE_ID);
    constexpr ShaderImageCube NULL_IMAGE_CUBE = ShaderImageCube(NULL_RESOURCE_ID);

    constexpr ShaderStorageImage1D NULL_STORAGE_IMAGE_1D = ShaderStorageImage1D(NULL_RESOURCE_ID);
    constexpr ShaderStorageImage2D NULL_STORAGE_IMAGE_2D = ShaderStorageImage2D(NULL_RESOURCE_ID);
    constexpr ShaderStorageImage3D NULL_STORAGE_IMAGE_3D = ShaderStorageImage3D(NULL_RESOURCE_ID);
    constexpr ShaderStorageImageCube NULL_STORAGE_IMAGE_CUBE = ShaderStorageImageCube(NULL_RESOURCE_ID);

    constexpr ShaderSampler NULL_SAMPLER = ShaderSampler(NULL_RESOURCE_ID);
}

#include "../../src/Rendering/Shaders/DrawIndirect.slang"