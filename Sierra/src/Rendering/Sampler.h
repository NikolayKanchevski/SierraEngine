//
// Created by Nikolay Kanchevski on 27.01.24.
//

#pragma once

#include "RenderingResource.h"
#include "DeviceResourceID.h"
#include "../../include/Sierra/Sierra.slang"

namespace Sierra
{

    enum class SamplerFilter : bool
    {
        Nearest,
        Linear
    };

    enum class SamplerAddressMode : u8
    {
        Repeat,
        MirroredRepeat,
        ClampToEdge,
        ClampToBorder
    };

    enum class SamplerAnisotropy : u8
    {
        x1,
        x2,
        x4,
        x8,
        x16,
        x32,
        x64
    };

    enum class SamplerCompareOperation : u8
    {
        None,
        Equal,
        NotEqual,
        Less,
        Greater,
        LessOrEqual,
        GreaterOrEqual
    };

    enum class SamplerBorderColor : u8
    {
        Transparent,
        White,
        Black
    };

    struct SamplerCreateInfo
    {
        std::string_view name = "Sampler";

        SamplerFilter magFilter = SamplerFilter::Nearest;
        SamplerFilter minFilter = SamplerFilter::Nearest;
        SamplerAddressMode addressMode = SamplerAddressMode::Repeat;
        SamplerCompareOperation compareOperation = SamplerCompareOperation::None;

        u32 maxSampledLevel = 1;
        SamplerAnisotropy anisotropy = SamplerAnisotropy::x1;
        SamplerBorderColor borderColor = SamplerBorderColor::Black;
    };

    class SIERRA_API Sampler : public virtual RenderingResource
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual operator ShaderSampler() const = 0;

    protected:
        /* --- CONSTRUCTORS --- */
        Sampler() = default;

    };

}
