//
// Created by Nikolay Kanchevski on 21.11.23.
//

#pragma once

#include "MetalResource.h"
#include "../RenderingInstance.h"

namespace Sierra
{

    class SIERRA_API MetalInstance final : public RenderingInstance, public MetalResource
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit MetalInstance(const RenderingInstanceCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::unique_ptr<Device> CreateDevice(const DeviceCreateInfo& createInfo) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] Version GetBackendVersion() const override { return metalVersion; }

    private:
        Version metalVersion = Version({ 0, 0, 0 });

    };

}
