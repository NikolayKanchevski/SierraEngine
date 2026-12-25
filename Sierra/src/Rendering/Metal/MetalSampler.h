//
// Created by Nikolay Kanchevski on 27.01.24.
//

#pragma once

#if !defined(__OBJC__)
    namespace Sierra
    {
        using MTLSamplerState = void;
    }
#endif

#include "../Sampler.h"
#include "MetalResource.h"

#include "MetalDevice.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API MTLSamplerMinMagFilter SamplerSampleModeToSamplerMinMagFilter(SamplerFilter sampleMode);
    [[nodiscard]] SIERRA_API MTLSamplerAddressMode SamplerAddressModeToSamplerAddressMode(SamplerAddressMode extendMode);
    [[nodiscard]] SIERRA_API NSUInteger SamplerAnisotropyToUInteger(SamplerAnisotropy anisotropy);
    [[nodiscard]] SIERRA_API MTLCompareFunction SamplerCompareOperationToCompareFunction(SamplerCompareOperation compareOperation);
    [[nodiscard]] SIERRA_API MTLSamplerBorderColor SamplerBorderColorToSamplerBorderColor(SamplerBorderColor borderColor);

    class SIERRA_API MetalSampler final : public Sampler, public MetalResource
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string_view GetName() const override;

        [[nodiscard]] id<MTLSamplerState> GetSamplerState() const { return samplerState; }

        /* --- OPERATORS --- */
        [[nodiscard]] operator ShaderSampler() const override { return ShaderSampler(std::to_underlying(resourceID)); }

        /* --- DESTRUCTOR --- */
        ~MetalSampler() override;

    private:
        friend class MetalDevice;

        /* --- CONSTRUCTORS --- */
        MetalSampler() = default;

        /* --- PROPERTIES --- */
        const MetalDevice* device = nullptr;

        id<MTLSamplerState> samplerState = nil;
        SamplerID resourceID = { };

    };

}
