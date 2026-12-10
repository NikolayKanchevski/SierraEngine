//
// Created by Nikolay Kanchevski on 21.11.23.
//

#pragma once

#if defined(__OBJC__)
    #include <Metal/Metal.h>
    #include <QuartzCore/QuartzCore.h>
#else
    namespace Sierra
    {
        #define nil nullptr
        using MTLResource = void;

        template<typename T>
        struct id
        {
            id(T* data) : data(data) { }
            volatile T* data = nil;
        };
    }
#endif

#include "../RenderingResource.h"

namespace Sierra
{

    /* --- TYPE DEFINITIONS --- */
    using MTLResource = void;

    class SIERRA_API MetalResource : public virtual RenderingResource
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string_view GetName() const override { return name; }
        [[nodiscard]] RenderingBackendType GetBackendType() const override { return RenderingBackendType::Metal; }

    protected:
        /* --- CONSTRUCTORS --- */
        MetalResource() = default;
        explicit MetalResource(std::string_view name);

        /* --- PROPERTIES --- */
        std::string name = { };

    };

}
