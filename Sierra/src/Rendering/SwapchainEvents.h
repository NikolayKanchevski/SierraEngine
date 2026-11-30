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
    public:
        /* --- COPY SEMANTICS --- */
        SwapchainEvent(const SwapchainEvent&) = delete;
        SwapchainEvent& operator=(const SwapchainEvent&) = delete;

        /* --- DESTRUCTORS --- */
        ~SwapchainEvent() noexcept override = default;

    protected:
        /* --- CONSTRUCTORS --- */
        SwapchainEvent() noexcept = default;

        /* --- MOVE SEMANTICS --- */
        SwapchainEvent(SwapchainEvent&&) = default;
        SwapchainEvent& operator=(SwapchainEvent&&) = default;

    };

    class SIERRA_API SwapchainResizeEvent final : public SwapchainEvent
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit SwapchainResizeEvent(Dimensions2D dimensions, float32 scaling) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] Dimensions2D GetDimensions() const noexcept { return dimensions; }
        [[nodiscard]] uint32 GetWidth() const noexcept { return dimensions.width; }
        [[nodiscard]] uint32 GetHeight() const noexcept { return dimensions.height; }
        [[nodiscard]] float32 GetScaling() const noexcept { return scaling; }

        /* --- COPY SEMANTICS --- */
        SwapchainResizeEvent(const SwapchainResizeEvent&) = delete;
        SwapchainResizeEvent& operator=(const SwapchainResizeEvent&) = delete;

        /* --- MOVE SEMANTICS --- */
        SwapchainResizeEvent(SwapchainResizeEvent&&) = default;
        SwapchainResizeEvent& operator=(SwapchainResizeEvent&&) = default;

        /* --- DESTRUCTOR --- */
        ~SwapchainResizeEvent() noexcept override = default;

    private:
        Dimensions2D dimensions = { };
        float32 scaling = 1.0f;

    };

}