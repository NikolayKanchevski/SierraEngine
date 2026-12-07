//
// Created by Nikolay Kanchevski on 07.12.26.
//

#include "EntityPicker.h"

namespace SierraEngine
{

    namespace
    {
        // Pixels, where no entity is drawn, keep the value entity IDs are cleared with
        constexpr uint32 NO_ENTITY_ID = std::numeric_limits<uint32>::max();
    }

    /* --- CONSTRUCTORS --- */

    EntityPicker::EntityPicker(const EntityPickerCreateInfo& createInfo)
        : framePicks(createInfo.concurrentFrameCount)
    {
        APP_THROW_IF(createInfo.concurrentFrameCount == 0, Sierra::InvalidValueError("Cannot create entity picker, as specified concurrent frame count must be greater than [0]"));
    }

    /* --- POLLING METHODS --- */

    std::optional<EntityPick> EntityPicker::Update()
    {
        // Move on to current frame, whose previous copy is done, as its command buffer has been waited for by now
        frameIndex = (frameIndex + 1) % static_cast<uint32>(framePicks.size());

        const std::optional<FramePick> framePick = std::exchange(framePicks[frameIndex], std::nullopt);
        if (!framePick.has_value()) return std::nullopt;

        const uint32* entityID = nullptr;
        if (!buffer->ReadAs(frameIndex * sizeof(uint32), entityID)) return std::nullopt;

        return EntityPick { .entity = *entityID != NO_ENTITY_ID ? std::optional(EntityID(*entityID)) : std::nullopt, .additive = framePick->additive };
    }

    void EntityPicker::Pick(const CommandFrame& commandFrame, const Sierra::Image& entityIDs, const Vector2 position, const bool additive)
    {
        if (buffer == nullptr)
        {
            buffer = commandFrame.device.CreateBuffer({
                .name = "Entity Picker Buffer",
                .memorySize = framePicks.size() * sizeof(uint32),
                .usage = Sierra::BufferUsage::DestinationMemory,
                .memoryLocation = Sierra::BufferMemoryLocation::Host
            });
        }

        // Copy ID of the pixel at position into the slot of current frame
        const uint64 offset = frameIndex * sizeof(uint32);
        const Vector2UInt lastPixel = { entityIDs.GetWidth() - 1, entityIDs.GetHeight() - 1 };
        const Vector2UInt pixel = glm::min(Vector2UInt(glm::clamp(position, 0.0f, 1.0f) * Vector2(entityIDs.GetWidth(), entityIDs.GetHeight())), lastPixel);
        if (commandFrame.commandBuffer.CopyImageToBuffer(entityIDs, *buffer, { .pixelOffset = { pixel.x, pixel.y, 0 }, .pixelRange = { 1, 1, 1 }, .destinationOffset = offset }) != Sierra::CommandResult::Success)
        {
            APP_WARNING("Could not copy entity ID at pixel [{0}, {1}] of image [{2}]", pixel.x, pixel.y, entityIDs.GetName());
            return;
        }

        // Let host read copied ID
        commandFrame.commandBuffer.SynchronizeBufferUsage(*buffer, { .previousUsage = Sierra::BufferCommandUsage::DeviceWrite, .nextUsage = Sierra::BufferCommandUsage::HostRead, .offset = offset, .memorySize = sizeof(uint32) });
        framePicks[frameIndex] = FramePick { .additive = additive };    }

}
