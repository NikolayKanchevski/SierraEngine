//
// Created by Nikolay Kanchevski on 22.12.26.
//

#pragma once

namespace Sierra
{

    struct _ShaderImage1D<let NON_UNIFORM : bool> : ShaderResource
    {
        /* --- TYPE DEFINITIONS --- */
        typealias NonUniformType = _ShaderImage1D<true>;

        /* --- CONSTANTS --- */
        const u32 ID = NULL_RESOURCE_ID;

        /* --- CONVERSIONS --- */
        [ForceInline] _ShaderImage1D<true> NonUniform() { return { ID }; }

        /* --- POLLING METHODS --- */
        [ForceInline] f32x4 Read(const u32 texel) { return GetSampledImage1D(GetIndex()).Load(i32x2(texel, 0)); }
        [ForceInline] f32x4 Read(const u32 level, const u32 texel) { return GetSampledImage1D(GetIndex()).Load(i32x2(texel, level)); }

        /* --- GETTER METHODS --- */
        [ForceInline] u32 GetDimensions() { u32 width; GetSampledImage1D(GetIndex()).GetDimensions(width); return width; }
        [ForceInline] u32 GetIndex() { if (NON_UNIFORM) return NonUniformResourceIndex(ID); return ID; }
    };

    typealias ShaderImage1D = _ShaderImage1D<false>;

    struct _ShaderImage2D<let NON_UNIFORM : bool> : ShaderResource
    {
        /* --- TYPE DEFINITIONS --- */
        typealias NonUniformType = _ShaderImage2D<true>;

        /* --- CONSTANTS --- */
        const u32 ID = NULL_RESOURCE_ID;

        /* --- CONVERSIONS --- */
        [ForceInline] _ShaderImage2D<true> NonUniform() { return { ID }; }

        /* --- POLLING METHODS --- */
        [ForceInline] f32x4 Read(const u32x2 texel) { return GetSampledImage2D(GetIndex()).Load(i32x3(texel, 0)); }
        [ForceInline] f32x4 Read(const u32 level, const u32x2 texel) { return GetSampledImage2D(GetIndex()).Load(i32x3(texel, level)); }

        /* --- GETTER METHODS --- */
        [ForceInline] u32x2 GetDimensions() { u32x2 dimensions; GetSampledImage2D(GetIndex()).GetDimensions(dimensions.x, dimensions.y); return dimensions; }
        [ForceInline] u32 GetIndex() { if (NON_UNIFORM) return NonUniformResourceIndex(ID); return ID; }
    };

    typealias ShaderImage2D = _ShaderImage2D<false>;

    struct _ShaderImage3D<let NON_UNIFORM : bool> : ShaderResource
    {
        /* --- TYPE DEFINITIONS --- */
        typealias NonUniformType = _ShaderImage3D<true>;

        /* --- CONSTANTS --- */
        const u32 ID = NULL_RESOURCE_ID;

        /* --- CONVERSIONS --- */
        [ForceInline] _ShaderImage3D<true> NonUniform() { return { ID }; }

        /* --- POLLING METHODS --- */
        [ForceInline] f32x4 Read(const u32x3 texel) { return GetSampledImage3D(GetIndex()).Load(i32x4(texel, 0)); }
        [ForceInline] f32x4 Read(const u32 level, const u32x3 texel) { return GetSampledImage3D(GetIndex()).Load(i32x4(texel, level)); }

        /* --- GETTER METHODS --- */
        [ForceInline] u32x3 GetDimensions() { u32x3 dimensions; GetSampledImage3D(GetIndex()).GetDimensions(dimensions.x, dimensions.y, dimensions.z); return dimensions; }
        [ForceInline] u32 GetIndex() { if (NON_UNIFORM) return NonUniformResourceIndex(ID); return ID; }
    };

    typealias ShaderImage3D = _ShaderImage3D<false>;

    struct _ShaderImageCube<let NON_UNIFORM : bool> : ShaderResource
    {
        /* --- TYPE DEFINITIONS --- */
        typealias NonUniformType = _ShaderImageCube<true>;

        /* --- CONSTANTS --- */
        u32 ID;

        /* --- CONVERSIONS --- */
        [ForceInline] _ShaderImageCube<true> NonUniform() { return { ID }; }

        /* --- GETTER METHODS --- */
        [ForceInline] u32x2 GetDimensions() { u32x2 dimensions; GetSampledImageCube(GetIndex()).GetDimensions(dimensions.x, dimensions.y); return dimensions; }
        [ForceInline] u32 GetIndex() { if (NON_UNIFORM) return NonUniformResourceIndex(ID); return ID; }
    };

    typealias ShaderImageCube = _ShaderImageCube<false>;

}

/* --- OPERATORS --- */
__generic<let A : bool, let B : bool> bool operator==(const Sierra::_ShaderImage1D<A> a, const Sierra::_ShaderImage1D<B> b) { return a.ID == b.ID; }
__generic<let A : bool, let B : bool> bool operator!=(const Sierra::_ShaderImage1D<A> a, const Sierra::_ShaderImage1D<B> b) { return a.ID != b.ID; }
__generic<let A : bool, let B : bool> bool operator==(const Sierra::_ShaderImage2D<A> a, const Sierra::_ShaderImage2D<B> b) { return a.ID == b.ID; }
__generic<let A : bool, let B : bool> bool operator!=(const Sierra::_ShaderImage2D<A> a, const Sierra::_ShaderImage2D<B> b) { return a.ID != b.ID; }
__generic<let A : bool, let B : bool> bool operator==(const Sierra::_ShaderImage3D<A> a, const Sierra::_ShaderImage3D<B> b) { return a.ID == b.ID; }
__generic<let A : bool, let B : bool> bool operator!=(const Sierra::_ShaderImage3D<A> a, const Sierra::_ShaderImage3D<B> b) { return a.ID != b.ID; }
__generic<let A : bool, let B : bool> bool operator==(const Sierra::_ShaderImageCube<A> a, const Sierra::_ShaderImageCube<B> b) { return a.ID == b.ID; }
__generic<let A : bool, let B : bool> bool operator!=(const Sierra::_ShaderImageCube<A> a, const Sierra::_ShaderImageCube<B> b) { return a.ID != b.ID; }
