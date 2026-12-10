//
// Created by Nikolay Kanchevski on 27.01.24.
//

#include "MetalSampler.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    MTLSamplerMinMagFilter SamplerSampleModeToSamplerMinMagFilter(const SamplerFilter sampleMode)
    {
        switch (sampleMode)
        {
            case SamplerFilter::Nearest:    return MTLSamplerMinMagFilterNearest;
            case SamplerFilter::Linear:     return MTLSamplerMinMagFilterLinear;
        }

        std::unreachable();
    }

    MTLSamplerMipFilter SamplerSampleModeToSamplerMTLSamplerMipFilter(const SamplerFilter sampleMode)
    {
        switch (sampleMode)
        {
            case SamplerFilter::Nearest:    return MTLSamplerMipFilterNearest;
            case SamplerFilter::Linear:     return MTLSamplerMipFilterLinear;
        }

        std::unreachable();
    }

    MTLSamplerAddressMode SamplerAddressModeToSamplerAddressMode(const SamplerAddressMode extendMode)
    {
        switch (extendMode)
        {
            case SamplerAddressMode::Repeat:             return MTLSamplerAddressModeRepeat;
            case SamplerAddressMode::MirroredRepeat:     return MTLSamplerAddressModeMirrorRepeat;
            case SamplerAddressMode::ClampToEdge:        return MTLSamplerAddressModeClampToEdge;
            case SamplerAddressMode::ClampToBorder:      return MTLSamplerAddressModeClampToBorderColor;
        }

        std::unreachable();
    }

    NSUInteger SamplerAnisotropyToUInteger(const SamplerAnisotropy anisotropy)
    {
        switch (anisotropy)
        {
            case SamplerAnisotropy::x1:     return 1;
            case SamplerAnisotropy::x2:     return 2;
            case SamplerAnisotropy::x4:     return 4;
            case SamplerAnisotropy::x8:     return 8;
            case SamplerAnisotropy::x16:    return 16;
            case SamplerAnisotropy::x32:    return 32;
            case SamplerAnisotropy::x64:    return 64;
        }

        std::unreachable();
    }

    MTLCompareFunction SamplerCompareOperationToCompareFunction(const SamplerCompareOperation compareOperation)
    {
        switch (compareOperation)
        {
            case SamplerCompareOperation::None:                return MTLCompareFunctionAlways;
            case SamplerCompareOperation::Equal:               return MTLCompareFunctionEqual;
            case SamplerCompareOperation::NotEqual:            return MTLCompareFunctionNotEqual;
            case SamplerCompareOperation::Less:                return MTLCompareFunctionLess;
            case SamplerCompareOperation::Greater:             return MTLCompareFunctionGreater;
            case SamplerCompareOperation::LessOrEqual:         return MTLCompareFunctionLessEqual;
            case SamplerCompareOperation::GreaterOrEqual:      return MTLCompareFunctionGreaterEqual;
        }

        std::unreachable();
    }

    MTLSamplerBorderColor SamplerBorderColorToSamplerBorderColor(const SamplerBorderColor borderColor)
    {
        switch (borderColor)
        {
            case SamplerBorderColor::Transparent:       return MTLSamplerBorderColorTransparentBlack;
            case SamplerBorderColor::White:             return MTLSamplerBorderColorOpaqueWhite;
            case SamplerBorderColor::Black:             return MTLSamplerBorderColorOpaqueBlack;
        }

        std::unreachable();
    }

    /* --- CONSTRUCTORS --- */

    DeviceResult MetalDevice::CreateSampler(const SamplerCreateInfo& createInfo, std::unique_ptr<Sampler>& outSampler) const
    {
        if (const DeviceResult result = Device::CreateSampler(createInfo, outSampler); result != DeviceResult::Success)
            return result;

        std::unique_ptr<MetalSampler> sampler(new MetalSampler());
        sampler->name = createInfo.name;
        sampler->device = this;

        MTLSamplerDescriptor* const samplerDescriptor = [[MTLSamplerDescriptor alloc] init];
        SetResourceName(samplerDescriptor, createInfo.name);

        // Set up sampler descriptor
        [samplerDescriptor setMagFilter: SamplerSampleModeToSamplerMinMagFilter(createInfo.magFilter)];
        [samplerDescriptor setMinFilter: SamplerSampleModeToSamplerMinMagFilter(createInfo.minFilter)];
        [samplerDescriptor setMipFilter: SamplerSampleModeToSamplerMTLSamplerMipFilter(createInfo.minFilter)];
        [samplerDescriptor setRAddressMode:SamplerAddressModeToSamplerAddressMode(createInfo.addressMode)];
        [samplerDescriptor setSAddressMode: samplerDescriptor.rAddressMode];
        [samplerDescriptor setTAddressMode: samplerDescriptor.rAddressMode];
        [samplerDescriptor setMaxAnisotropy: SamplerAnisotropyToUInteger(createInfo.anisotropy)];
        [samplerDescriptor setCompareFunction: SamplerCompareOperationToCompareFunction(createInfo.compareOperation)];
        [samplerDescriptor setLodMinClamp: 0.0f];
        [samplerDescriptor setLodMaxClamp: static_cast<f32>(createInfo.maxSampledLevel)];
        [samplerDescriptor setBorderColor: SamplerBorderColorToSamplerBorderColor(createInfo.borderColor)];
        [samplerDescriptor setNormalizedCoordinates: YES];
        [samplerDescriptor setSupportArgumentBuffers: YES];

        // Create sampler state
        sampler->samplerState = [GetMetalDevice() newSamplerStateWithDescriptor: samplerDescriptor];
        [samplerDescriptor release];

        if (sampler->samplerState == nil)
        {
            SR_ERROR("Could not create sampler [{0}] on device [{1}]", createInfo.name, GetName());
            return DeviceResult::Unknown;
        }

        // Make sampler accessible from shaders
        sampler->samplerID = GetResourceTable().AddSampler(sampler->samplerState);

        outSampler = std::move(sampler);
        return DeviceResult::Success;
    }

    /* --- GETTER METHODS --- */

    std::string_view MetalSampler::GetName() const
    {
        return { samplerState.label.UTF8String, samplerState.label.length };
    }

    /* --- DESTRUCTOR --- */

    MetalSampler::~MetalSampler()
    {
        // NOTE: Samplers are only destroyed once the GPU is done with them (see DestructionScheduler), so their slots can be reused right away
        if (samplerState != nil) device->GetResourceTable().RemoveSampler(samplerID);

        [samplerState release];
    }

}