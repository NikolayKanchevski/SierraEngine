//
// Created by Nikolay Kanchevski on 22.12.26.
//

#pragma once

namespace Sierra
{

    struct _ShaderUniformBuffer<let NON_UNIFORM : bool> : ShaderResource
    {
        /* --- TYPE DEFINITIONS --- */
        typealias NonUniformType = _ShaderUniformBuffer<true>;

        /* --- CONSTANTS --- */
        const u32 ID = NULL_RESOURCE_ID;

        /* --- CONVERSIONS --- */
        [ForceInline] _ShaderUniformBuffer<true> NonUniform() { return { ID }; }

        /* --- POLLING METHODS --- */
        [ForceInline] T ReadAs<T>() { return _sierraUniformBuffers[GetIndex()].asOpaqueDescriptor<ConstantBuffer<T>>(); }

        /* --- GETTER METHODS --- */
        [ForceInline] u32 GetIndex() { if (NON_UNIFORM) return NonUniformResourceIndex(ID); return ID; }
    };

    typealias ShaderUniformBuffer = _ShaderUniformBuffer<false>;

}

/* --- OPERATORS --- */
__generic<let A : bool, let B : bool> bool operator==(const Sierra::_ShaderUniformBuffer<A> a, const Sierra::_ShaderUniformBuffer<B> b) { return a.ID == b.ID; }
__generic<let A : bool, let B : bool> bool operator!=(const Sierra::_ShaderUniformBuffer<A> a, const Sierra::_ShaderUniformBuffer<B> b) { return a.ID != b.ID; }
