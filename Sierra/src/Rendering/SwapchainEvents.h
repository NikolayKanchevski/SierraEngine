//
// Created by Nikolay Kanchevski on 25.09.24.
//

#pragma once

#include "../Events/Event.h"
#include "../Utilities/Dimensions.h"

namespace Sierra
{

    class SIERRA_API SwapchainEvent : public Event
    {
    protected:
        /* --- CONSTRUCTORS --- */
        SwapchainEvent() = default;

    };

    class SIERRA_API SwapchainResizeEvent final : public SwapchainEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit SwapchainResizeEvent(Dimensions2D dimensions, f32 scaling);

        /* --- GETTER METHODS --- */
        [[nodiscard]] Dimensions2D GetDimensions() const { return dimensions; }
        [[nodiscard]] u32 GetWidth() const { return dimensions.width; }
        [[nodiscard]] u32 GetHeight() const { return dimensions.height; }
        [[nodiscard]] f32 GetScaling() const { return scaling; }

    private:
        Dimensions2D dimensions = { };
        f32 scaling = 1.0f;

    };

}