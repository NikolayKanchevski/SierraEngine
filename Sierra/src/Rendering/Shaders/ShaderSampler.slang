//
// Created by Nikolay Kanchevski on 22.12.26.
//

#pragma once

#include "ShaderImage.slang"

namespace Sierra
{

    // NOTE: Texture offsets must be compile-time constants, hence the constexpr parameters (Slang's own modifier, as Sierra.slang only redefines the keyword around this file)
    struct _ShaderSampler<let NON_UNIFORM : bool> : ShaderResource
    {
        /* --- TYPE DEFINITIONS --- */
        typealias NonUniformType = _ShaderSampler<true>;

        /* --- CONSTANTS --- */
        const u32 ID = NULL_RESOURCE_ID;

        /* --- CONVERSIONS --- */
        [ForceInline] _ShaderSampler<true> NonUniform() { return { ID }; }

        /* --- POLLING METHODS --- */
        [ForceInline] f32x4 Sample<let IMAGE_NON_UNIFORM : bool>(const _ShaderImage1D<IMAGE_NON_UNIFORM> image, const f32 u) { return GetSampledImage1D(image.GetIndex()).Sample(GetSampler(GetIndex()), u); }
        [ForceInline] f32x4 Sample<let IMAGE_NON_UNIFORM : bool>(const _ShaderImage2D<IMAGE_NON_UNIFORM> image, const f32x2 uv) { return GetSampledImage2D(image.GetIndex()).Sample(GetSampler(GetIndex()), uv); }
        [ForceInline] f32x4 Sample<let IMAGE_NON_UNIFORM : bool>(const _ShaderImage2D<IMAGE_NON_UNIFORM> image, const f32x2 uv, constexpr i32x2 offset) { return GetSampledImage2D(image.GetIndex()).Sample(GetSampler(GetIndex()), uv, offset); }
        [ForceInline] f32x4 Sample<let IMAGE_NON_UNIFORM : bool>(const _ShaderImage3D<IMAGE_NON_UNIFORM> image, const f32x3 uvw) { return GetSampledImage3D(image.GetIndex()).Sample(GetSampler(GetIndex()), uvw); }
        [ForceInline] f32x4 Sample<let IMAGE_NON_UNIFORM : bool>(const _ShaderImage3D<IMAGE_NON_UNIFORM> image, const f32x3 uvw, constexpr i32x3 offset) { return GetSampledImage3D(image.GetIndex()).Sample(GetSampler(GetIndex()), uvw, offset); }
        [ForceInline] f32x4 Sample<let IMAGE_NON_UNIFORM : bool>(const _ShaderImageCube<IMAGE_NON_UNIFORM> image, const f32x3 direction) { return GetSampledImageCube(image.GetIndex()).Sample(GetSampler(GetIndex()), direction); }

        [ForceInline] f32x4 SampleLevel<let IMAGE_NON_UNIFORM : bool>(const _ShaderImage1D<IMAGE_NON_UNIFORM> image, const f32 u, const f32 level) { return GetSampledImage1D(image.GetIndex()).SampleLevel(GetSampler(GetIndex()), u, level); }
        [ForceInline] f32x4 SampleLevel<let IMAGE_NON_UNIFORM : bool>(const _ShaderImage2D<IMAGE_NON_UNIFORM> image, const f32x2 uv, const f32 level) { return GetSampledImage2D(image.GetIndex()).SampleLevel(GetSampler(GetIndex()), uv, level); }
        [ForceInline] f32x4 SampleLevel<let IMAGE_NON_UNIFORM : bool>(const _ShaderImage2D<IMAGE_NON_UNIFORM> image, const f32x2 uv, const f32 level, constexpr i32x2 offset) { return GetSampledImage2D(image.GetIndex()).SampleLevel(GetSampler(GetIndex()), uv, level, offset); }
        [ForceInline] f32x4 SampleLevel<let IMAGE_NON_UNIFORM : bool>(const _ShaderImage3D<IMAGE_NON_UNIFORM> image, const f32x3 uvw, const f32 level) { return GetSampledImage3D(image.GetIndex()).SampleLevel(GetSampler(GetIndex()), uvw, level); }
        [ForceInline] f32x4 SampleLevel<let IMAGE_NON_UNIFORM : bool>(const _ShaderImage3D<IMAGE_NON_UNIFORM> image, const f32x3 uvw, const f32 level, constexpr i32x3 offset) { return GetSampledImage3D(image.GetIndex()).SampleLevel(GetSampler(GetIndex()), uvw, level, offset); }
        [ForceInline] f32x4 SampleLevel<let IMAGE_NON_UNIFORM : bool>(const _ShaderImageCube<IMAGE_NON_UNIFORM> image, const f32x3 direction, const f32 level) { return GetSampledImageCube(image.GetIndex()).SampleLevel(GetSampler(GetIndex()), direction, level); }

        [ForceInline] f32x4 SampleRed<let IMAGE_NON_UNIFORM : bool>(const _ShaderImage2D<IMAGE_NON_UNIFORM> image, const f32x2 uv) { return GetSampledImage2D(image.GetIndex()).GatherRed(GetSampler(GetIndex()), uv); }
        [ForceInline] f32x4 SampleRed<let IMAGE_NON_UNIFORM : bool>(const _ShaderImage2D<IMAGE_NON_UNIFORM> image, const f32x2 uv, constexpr i32x2 offset) { return GetSampledImage2D(image.GetIndex()).GatherRed(GetSampler(GetIndex()), uv, offset); }
        [ForceInline] f32x4 SampleGreen<let IMAGE_NON_UNIFORM : bool>(const _ShaderImage2D<IMAGE_NON_UNIFORM> image, const f32x2 uv) { return GetSampledImage2D(image.GetIndex()).GatherGreen(GetSampler(GetIndex()), uv); }
        [ForceInline] f32x4 SampleGreen<let IMAGE_NON_UNIFORM : bool>(const _ShaderImage2D<IMAGE_NON_UNIFORM> image, const f32x2 uv, constexpr i32x2 offset) { return GetSampledImage2D(image.GetIndex()).GatherGreen(GetSampler(GetIndex()), uv, offset); }
        [ForceInline] f32x4 SampleBlue<let IMAGE_NON_UNIFORM : bool>(const _ShaderImage2D<IMAGE_NON_UNIFORM> image, const f32x2 uv) { return GetSampledImage2D(image.GetIndex()).GatherBlue(GetSampler(GetIndex()), uv); }
        [ForceInline] f32x4 SampleBlue<let IMAGE_NON_UNIFORM : bool>(const _ShaderImage2D<IMAGE_NON_UNIFORM> image, const f32x2 uv, constexpr i32x2 offset) { return GetSampledImage2D(image.GetIndex()).GatherBlue(GetSampler(GetIndex()), uv, offset); }
        [ForceInline] f32x4 SampleAlpha<let IMAGE_NON_UNIFORM : bool>(const _ShaderImage2D<IMAGE_NON_UNIFORM> image, const f32x2 uv) { return GetSampledImage2D(image.GetIndex()).GatherAlpha(GetSampler(GetIndex()), uv); }
        [ForceInline] f32x4 SampleAlpha<let IMAGE_NON_UNIFORM : bool>(const _ShaderImage2D<IMAGE_NON_UNIFORM> image, const f32x2 uv, constexpr i32x2 offset) { return GetSampledImage2D(image.GetIndex()).GatherAlpha(GetSampler(GetIndex()), uv, offset); }

        /* --- GETTER METHODS --- */
        [ForceInline] u32 GetIndex() { if (NON_UNIFORM) return NonUniformResourceIndex(ID); return ID; }
    };

    typealias ShaderSampler = _ShaderSampler<false>;

}

/* --- OPERATORS --- */
__generic<let A : bool, let B : bool> bool operator==(const Sierra::_ShaderSampler<A> a, const Sierra::_ShaderSampler<B> b) { return a.ID == b.ID; }
__generic<let A : bool, let B : bool> bool operator!=(const Sierra::_ShaderSampler<A> a, const Sierra::_ShaderSampler<B> b) { return a.ID != b.ID; }
