//
// Created by Nikolay Kanchevski on 28.12.23.
//

#pragma once

#if !defined(__OBJC__)
    namespace Sierra
    {
        using MTLFunction = void;
    }
#endif

#include "../Shader.h"
#include "MetalResource.h"

#include "MetalDevice.h"

namespace Sierra
{

    class SIERRA_API MetalShader final : public Shader, public MetalResource
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string_view GetName() const override;
        [[nodiscard]] id<MTLFunction> GetEntryFunction() const { return entryFunction; }
        [[nodiscard]] u32x3 GetWorkGroupSize() const { return workGroupSize; }

        /* --- DESTRUCTOR --- */
        ~MetalShader() override;

    private:
        friend class MetalDevice;

        /* --- CONSTRUCTORS --- */
        MetalShader() = default;

        /* --- PROPERTIES --- */
        id<MTLFunction> entryFunction = nil;
        u32x3 workGroupSize = { 1, 1, 1 };

    };

}
