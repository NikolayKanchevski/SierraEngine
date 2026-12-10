//
// Created by Nikolay Kanchevski on 09.09.23.
//

#pragma once

#include "RenderingBackendType.h"

namespace Sierra
{

    enum class [[nodiscard]] DeviceResult : u8
    {
        Unknown,
        Success,
        InvalidCreateInfo,
        LimitExceeded,
        InsufficientRAM,
        InsufficientVRAM,
        UnsupportedFeature,
        UnsupportedFormat
    };

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API std::string_view DeviceResultToString(DeviceResult result);

    class SIERRA_API RenderingResource
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual std::string_view GetName() const = 0;
        [[nodiscard]] virtual RenderingBackendType GetBackendType() const = 0;

        /* --- COPY SEMANTICS --- */
        RenderingResource(const RenderingResource&) = delete;
        RenderingResource& operator=(const RenderingResource&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~RenderingResource() = default;

    protected:
        /* --- CONSTRUCTORS --- */
        RenderingResource() = default;

    };

    /* --- CONCEPTS --- */
    template<typename T>
    concept RenderingResourceType = std::is_base_of_v<RenderingResource, T> && !std::is_same_v<RenderingResource, T>;

}
