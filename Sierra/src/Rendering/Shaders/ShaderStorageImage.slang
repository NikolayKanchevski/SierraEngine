//
// Created by Nikolay Kanchevski on 22.12.26.
//

#pragma once

namespace Sierra
{

    struct _ShaderStorageImage1D<let NON_UNIFORM : bool> : ShaderResource
    {
        /* --- TYPE DEFINITIONS --- */
        typealias NonUniformType = _ShaderStorageImage1D<true>;

        /* --- CONSTANTS --- */
        const u32 ID = NULL_RESOURCE_ID;

        /* --- CONVERSIONS --- */
        [ForceInline] _ShaderStorageImage1D<true> NonUniform() { return { ID }; }

        /* --- POLLING METHODS --- */
        [ForceInline] f32x4 Read(const u32 texel) { return GetStorageImage1D(GetIndex()).Load(texel); }
        [ForceInline] void Write(const u32 texel, const f32x4 value) { GetStorageImage1D(GetIndex())[texel] = value; }

        /* --- GETTER METHODS --- */
        [ForceInline] u32 GetDimensions() { u32 width; GetStorageImage1D(GetIndex()).GetDimensions(width); return width; }
        [ForceInline] u32 GetIndex() { if (NON_UNIFORM) return NonUniformResourceIndex(ID); return ID; }
    };

    typealias ShaderStorageImage1D = _ShaderStorageImage1D<false>;

    struct _ShaderStorageImage2D<let NON_UNIFORM : bool> : ShaderResource
    {
        /* --- TYPE DEFINITIONS --- */
        typealias NonUniformType = _ShaderStorageImage2D<true>;

        /* --- CONSTANTS --- */
        const u32 ID = NULL_RESOURCE_ID;

        /* --- CONVERSIONS --- */
        [ForceInline] _ShaderStorageImage2D<true> NonUniform() { return { ID }; }

        /* --- POLLING METHODS --- */
        [ForceInline] f32x4 Read(const u32x2 texel) { return GetStorageImage2D(GetIndex()).Load(texel); }
        [ForceInline] void Write(const u32x2 texel, const f32x4 value) { GetStorageImage2D(GetIndex())[texel] = value; }

        /* --- GETTER METHODS --- */
        [ForceInline] u32x2 GetDimensions() { u32x2 dimensions; GetStorageImage2D(GetIndex()).GetDimensions(dimensions.x, dimensions.y); return dimensions; }
        [ForceInline] u32 GetIndex() { if (NON_UNIFORM) return NonUniformResourceIndex(ID); return ID; }
    };

    typealias ShaderStorageImage2D = _ShaderStorageImage2D<false>;

    struct _ShaderStorageImage3D<let NON_UNIFORM : bool> : ShaderResource
    {
        /* --- TYPE DEFINITIONS --- */
        typealias NonUniformType = _ShaderStorageImage3D<true>;

        /* --- CONSTANTS --- */
        const u32 ID = NULL_RESOURCE_ID;

        /* --- CONVERSIONS --- */
        [ForceInline] _ShaderStorageImage3D<true> NonUniform() { return { ID }; }

        /* --- POLLING METHODS --- */
        [ForceInline] f32x4 Read(const u32x3 texel) { return GetStorageImage3D(GetIndex()).Load(texel); }
        [ForceInline] void Write(const u32x3 texel, const f32x4 value) { GetStorageImage3D(GetIndex())[texel] = value; }

        /* --- GETTER METHODS --- */
        [ForceInline] u32x3 GetDimensions() { u32x3 dimensions; GetStorageImage3D(GetIndex()).GetDimensions(dimensions.x, dimensions.y, dimensions.z); return dimensions; }
        [ForceInline] u32 GetIndex() { if (NON_UNIFORM) return NonUniformResourceIndex(ID); return ID; }
    };

    typealias ShaderStorageImage3D = _ShaderStorageImage3D<false>;

    struct _ShaderStorageImageCube<let NON_UNIFORM : bool> : ShaderResource
    {
        /* --- TYPE DEFINITIONS --- */
        typealias NonUniformType = _ShaderStorageImageCube<true>;

        /* --- CONSTANTS --- */
        const u32 ID = NULL_RESOURCE_ID;

        /* --- CONVERSIONS --- */
        [ForceInline] _ShaderStorageImageCube<true> NonUniform() { return { ID }; }

        /* --- POLLING METHODS --- */
        // NOTE: Z of a texel is the face it is on, in the order of +X, -X, +Y, -Y, +Z, -Z
        [ForceInline] f32x4 Read(const u32x3 texel) { return GetStorageImageCube(GetIndex()).Load(texel); }
        [ForceInline] void Write(const u32x3 texel, const f32x4 value) { GetStorageImageCube(GetIndex())[texel] = value; }

        /* --- GETTER METHODS --- */
        [ForceInline] u32x2 GetDimensions() { u32x3 dimensions; GetStorageImageCube(GetIndex()).GetDimensions(dimensions.x, dimensions.y, dimensions.z); return dimensions.xy; }
        [ForceInline] u32 GetIndex() { if (NON_UNIFORM) return NonUniformResourceIndex(ID); return ID; }
    };

    typealias ShaderStorageImageCube = _ShaderStorageImageCube<false>;

}

/* --- OPERATORS --- */
__generic<let A : bool, let B : bool> bool operator==(const Sierra::_ShaderStorageImage1D<A> a, const Sierra::_ShaderStorageImage1D<B> b) { return a.ID == b.ID; }
__generic<let A : bool, let B : bool> bool operator!=(const Sierra::_ShaderStorageImage1D<A> a, const Sierra::_ShaderStorageImage1D<B> b) { return a.ID != b.ID; }
__generic<let A : bool, let B : bool> bool operator==(const Sierra::_ShaderStorageImage2D<A> a, const Sierra::_ShaderStorageImage2D<B> b) { return a.ID == b.ID; }
__generic<let A : bool, let B : bool> bool operator!=(const Sierra::_ShaderStorageImage2D<A> a, const Sierra::_ShaderStorageImage2D<B> b) { return a.ID != b.ID; }
__generic<let A : bool, let B : bool> bool operator==(const Sierra::_ShaderStorageImage3D<A> a, const Sierra::_ShaderStorageImage3D<B> b) { return a.ID == b.ID; }
__generic<let A : bool, let B : bool> bool operator!=(const Sierra::_ShaderStorageImage3D<A> a, const Sierra::_ShaderStorageImage3D<B> b) { return a.ID != b.ID; }
__generic<let A : bool, let B : bool> bool operator==(const Sierra::_ShaderStorageImageCube<A> a, const Sierra::_ShaderStorageImageCube<B> b) { return a.ID == b.ID; }
__generic<let A : bool, let B : bool> bool operator!=(const Sierra::_ShaderStorageImageCube<A> a, const Sierra::_ShaderStorageImageCube<B> b) { return a.ID != b.ID; }
