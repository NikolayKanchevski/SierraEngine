//
// Created by Nikolay Kanchevski on 09.09.23.
//

#pragma once

#include "../RenderingResource.h"

namespace Sierra
{

    class SIERRA_API VulkanResource : public virtual RenderingResource
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string_view GetName() const override { return name; }
        [[nodiscard]] RenderingBackendType GetBackendType() const override { return RenderingBackendType::Vulkan; }

    protected:
        /* --- TYPE DEFINITIONS --- */
        using VkNumericHandle = u64;
        using VkPointerHandle = void*;

        /* --- CONSTRUCTORS --- */
        VulkanResource() = default;
        explicit VulkanResource(std::string_view name);

        /* --- PROPERTIES --- */
        std::string name = { };

    };

}
