//
// Created by Nikolay Kanchevski on 13.10.24.
//

#pragma once

#include "RenderingResource.h"

#include "CommandBuffer.h"

namespace Sierra
{

    enum class QueueOperations : u8
    {
        None                = 0x0000,
        Graphics            = 0x0001,
        Compute             = 0x0002,
        Transfer            = 0x0004,
        All                 = Graphics | Compute | Transfer
    };
    SR_DEFINE_ENUM_FLAG_OPERATORS(QueueOperations);

    struct QueueRequirements
    {
        QueueOperations operations = QueueOperations::All;
    };

    enum class QueueSharing : bool
    {
        Exclusive,
        Shared
    };

    struct QueueCreateInfo
    {
        std::string_view name = "Queue";
        QueueRequirements requirements = { };
        QueueSharing preferredSharing = QueueSharing::Exclusive;
    };

    class SIERRA_API Queue : public virtual RenderingResource
    {
    public:
        /* --- POLLING METHODS --- */
        virtual DeviceResult CreateCommandBuffer(const CommandBufferCreateInfo& createInfo, std::unique_ptr<CommandBuffer>& outCommandBuffer) const = 0;

        [[nodiscard]] CommandResult SubmitCommandBuffer(const CommandBuffer& commandBuffer) const;
        [[nodiscard]] virtual CommandResult SubmitCommandBuffer(const CommandBuffer& commandBuffer, std::span<const std::reference_wrapper<const CommandBuffer>> commandBuffersToWait) const;
        virtual CommandResult WaitForCommandBuffer(const CommandBuffer& commandBuffer) const;

        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual QueueOperations GetOperations() const = 0;

    protected:
        /* --- CONSTRUCTORS --- */
        Queue() = default;

    };

}
