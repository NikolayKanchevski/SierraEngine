//
// Created by Nikolay Kanchevski on 27.01.24.
//

#pragma once

#if !defined(__OBJC__)
    namespace Sierra
    {
        using MTLComputePipelineState = void;
    }
#endif

#include "../ComputePipeline.h"
#include "MetalResource.h"

#include "MetalDevice.h"

namespace Sierra
{

    class SIERRA_API MetalComputePipeline final : public ComputePipeline, public MetalResource
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string_view GetName() const override;
        [[nodiscard]] id<MTLComputePipelineState> GetComputePipelineState() const { return computePipelineState; }
        [[nodiscard]] u32x3 GetWorkGroupSize() const { return workGroupSize; }

        /* --- DESTRUCTOR --- */
        ~MetalComputePipeline() override;

    private:
        friend class MetalDevice;

        /* --- CONSTRUCTORS --- */
        MetalComputePipeline() = default;

        /* --- PROPERTIES --- */
        id<MTLComputePipelineState> computePipelineState = nil;
        u32x3 workGroupSize = { 1, 1, 1 };

    };

}
