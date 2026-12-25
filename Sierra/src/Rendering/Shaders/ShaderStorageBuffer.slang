//
// Created by Nikolay Kanchevski on 22.12.26.
//

#pragma once

namespace Sierra
{

    struct _ShaderStorageBuffer<let NON_UNIFORM : bool> : ShaderResource
    {
        /* --- TYPE DEFINITIONS --- */
        typealias NonUniformType = _ShaderStorageBuffer<true>;

        /* --- CONSTANTS --- */
        const u32 ID = NULL_RESOURCE_ID;

        /* --- CONVERSIONS --- */
        [ForceInline] _ShaderStorageBuffer<true> NonUniform() { return { ID }; }

        /* --- POLLING METHODS --- */
        [ForceInline] T ReadAs<T>(const u32 index = 0) { return _sierraStorageBuffers[GetIndex()].asOpaqueDescriptor<StructuredBuffer<T>>()[index]; }
        [ForceInline] void WriteAs<T>(const u32 index, const T value) { _sierraStorageBuffers[GetIndex()].asOpaqueDescriptor<RWStructuredBuffer<T>>()[index] = value; }

        /* --- GETTER METHODS --- */
        [ForceInline] u32 GetIndex() { if (NON_UNIFORM) return NonUniformResourceIndex(ID); return ID; }
    };

    typealias ShaderStorageBuffer = _ShaderStorageBuffer<false>;

}

/* --- OPERATORS --- */
__generic<let A : bool, let B : bool> bool operator==(const Sierra::_ShaderStorageBuffer<A> a, const Sierra::_ShaderStorageBuffer<B> b) { return a.ID == b.ID; }
__generic<let A : bool, let B : bool> bool operator!=(const Sierra::_ShaderStorageBuffer<A> a, const Sierra::_ShaderStorageBuffer<B> b) { return a.ID != b.ID; }
