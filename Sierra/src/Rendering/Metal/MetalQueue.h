//
// Created by Nikolay Kanchevski on 15.10.24.
//

#pragma once

#if !defined(__OBJC__)
    namespace Sierra
    {
        using MTLCommandQueue = void;
        using MTLSharedEventListener = void;
    }
#endif

#include "../Queue.h"
#include "MetalResource.h"

#include "MetalDevice.h"

namespace Sierra
{

    class SIERRA_API MetalQueue final : public Queue, public MetalResource
    {
    public:
        /* --- POLLING METHODS --- */
        DeviceResult CreateCommandBuffer(const CommandBufferCreateInfo& createInfo, std::unique_ptr<CommandBuffer>& outCommandBuffer) const override;
        [[nodiscard]] CommandResult SubmitCommandBuffer(const CommandBuffer& commandBuffer, std::span<const std::reference_wrapper<const CommandBuffer>> commandBuffersToWait) const override;
        CommandResult WaitForCommandBuffer(const CommandBuffer& commandBuffer) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] QueueOperations GetOperations() const override { return QueueOperations::All; }

        [[nodiscard]] id<MTLCommandQueue> GetMetalCommandQueue() const { return device->GetMetalCommandQueue(); } // Shared by every queue (see MetalDevice::CommitCommandBuffer())
        [[nodiscard]] const MetalDevice& GetDevice() const { return *device; }

        /* --- DESTRUCTOR --- */
        ~MetalQueue() override;

    private:
        friend class MetalDevice;

        /* --- CONSTRUCTORS --- */
        MetalQueue() = default;

        /* --- PROPERTIES --- */
        const MetalDevice* device = nullptr;

        MTLSharedEventListener* semaphoreListener = nil;

    };

}