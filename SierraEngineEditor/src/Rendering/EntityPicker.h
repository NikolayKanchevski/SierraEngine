//
// Created by Nikolay Kanchevski on 07.12.26.
//

#pragma once

#include <SierraEngine/src/Rendering/CommandFrame.h>
#include <SierraEngine/src/Scene/EntityID.h>

namespace SierraEngine
{

    struct EntityPickerCreateInfo
    {
        uint32 concurrentFrameCount = 0;
    };

    struct EntityPick
    {
        std::optional<EntityID> entity = std::nullopt; // Empty, if no entity was drawn at the picked position
        bool additive = false;                         // Whether entity is toggled within the selection, rather than replacing it
    };

    class EntityPicker final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit EntityPicker(const EntityPickerCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::optional<EntityPick> Update();
        void Pick(const CommandFrame& commandFrame, const Sierra::Image& entityIDs, Vector2 position, bool additive);

        /* --- COPY SEMANTICS --- */
        EntityPicker(const EntityPicker&) = delete;
        EntityPicker& operator=(const EntityPicker&) = delete;

        /* --- MOVE SEMANTICS --- */
        EntityPicker(EntityPicker&&) noexcept = default;
        EntityPicker& operator=(EntityPicker&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~EntityPicker() noexcept = default;

    private:
        std::unique_ptr<Sierra::Buffer> buffer = nullptr; // Holds an ID for each concurrent frame, so frames in flight never copy over one yet to be read

        struct FramePick
        {
            bool additive = false;
        };
        std::vector<std::optional<FramePick>> framePicks = { }; // Pick each concurrent frame copied an ID for, if any
        uint32 frameIndex = 0;

    };

}
