//
// Created by Nikolay Kanchevski on 27.01.24.
//

#pragma once

#include "RenderingResource.h"
#include "ResourceID.h"

namespace Sierra
{

    enum class SamplerFilter : bool
    {
        Nearest,
        Linear
    };

    enum class SamplerAddressMode : uint8
    {
        Repeat,
        MirroredRepeat,
        ClampToEdge,
        ClampToBorder
    };

    enum class SamplerAnisotropy : uint8
    {
        x1,
        x2,
        x4,
        x8,
        x16,
        x32,
        x64
    };

    enum class SamplerCompareOperation : uint8
    {
        None,
        Equal,
        NotEqual,
        Less,
        Greater,
        LessOrEqual,
        GreaterOrEqual
    };

    enum class SamplerBorderColor : uint8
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

        uint32 maxSampledLevel = 1;
        SamplerAnisotropy anisotropy = SamplerAnisotropy::x1;
        SamplerBorderColor borderColor = SamplerBorderColor::Black;
    };

    struct SamplerID final : ResourceID { };

    class SIERRA_API Sampler : public virtual RenderingResource
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual SamplerID GetID() const noexcept = 0;

        /* --- COPY SEMANTICS --- */
        Sampler(const Sampler&) = delete;
        Sampler& operator=(const Sampler&) = delete;

        /* --- DESTRUCTOR --- */
        ~Sampler() noexcept override = default;

    protected:
        /* --- CONSTRUCTORS --- */
        explicit Sampler(const SamplerCreateInfo& createInfo);

        /* --- MOVE SEMANTICS --- */
        Sampler(Sampler&&) noexcept = default;
        Sampler& operator=(Sampler&&) noexcept = default;

    };

}
