//
// Created by Nikolay Kanchevski on 6.12.23.
//

#pragma once

#include "RenderingResource.h"
#include "../Windowing/Window.h"

#include "CommandBuffer.h"
#include "SwapchainEvents.h"

namespace Sierra
{

    /* --- CONCEPTS --- */
    template<typename T>
    concept SwapchainEventType = std::is_base_of_v<SwapchainEvent, T> && !std::is_same_v<SwapchainEvent, std::decay_t<T>>;

    enum class SwapchainPresentationMode : bool
    {
        Immediate,
        VSync
    };

    enum class SwapchainBuffering : bool
    {
        DoubleBuffering,
        TripleBuffering
    };

    enum class SwapchainImageMemoryType : u8
    {
        UNorm8,
        SRGB8,
        UNorm16
    };

    enum class [[nodiscard]] SwapchainResult : u8
    {
        Unknown,
        Success,
        WindowClosed,
        CommandBufferNotSubmitted,
        SurfaceLost,
        DeviceLost
    };

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API std::string_view SwapchainResultToString(SwapchainResult result);

    struct SwapchainCreateInfo
    {
        std::string_view name = "Swapchain";
        Window& window;
        SwapchainPresentationMode preferredPresentationMode = SwapchainPresentationMode::VSync;
        SwapchainBuffering preferredBuffering = !SR_PLATFORM_MOBILE ? SwapchainBuffering::TripleBuffering : SwapchainBuffering::DoubleBuffering;
        SwapchainImageMemoryType preferredImageMemoryType = SwapchainImageMemoryType::UNorm8;
    };

    class SIERRA_API Swapchain : public virtual RenderingResource
    {
    public:
        /* --- TYPE DEFINITIONS --- */
        template<SwapchainEventType EventType>
        using EventCallback = std::function<bool(const EventType&)>;

        /* --- POLLING METHODS --- */
        virtual SwapchainResult AcquireNextImage();
        virtual SwapchainResult Present(CommandBuffer& commandBuffer);

        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual u32 GetCurrentFrameIndex() const = 0;
        [[nodiscard]] virtual u32 GetCurrentImageIndex() const = 0;
        [[nodiscard]] virtual u32 GetConcurrentFrameCount() const = 0;

        [[nodiscard]] u32 GetWidth() const { return GetImage(0).GetWidth(); }
        [[nodiscard]] u32 GetHeight() const { return GetImage(0).GetHeight(); }
        [[nodiscard]] virtual f32 GetScaling() const = 0;

        [[nodiscard]] virtual const Image& GetImage(u32 frameIndex) const = 0;
        [[nodiscard]] virtual const Window& GetWindow() const = 0;
        [[nodiscard]] const Image& GetCurrentImage() const { return GetImage(GetCurrentImageIndex()); }

        /* --- EVENTS --- */
        template<SwapchainEventType EventType>
        EventSubscriptionID AddEventListener(const EventCallback<EventType>&);
        
        template<SwapchainEventType EventType>
        bool RemoveEventListener(EventSubscriptionID);

    protected:
        /* --- CONSTRUCTORS --- */
        Swapchain() = default;

        /* --- GETTER METHODS --- */
        [[nodiscard]] EventDispatcher<SwapchainResizeEvent>& GetSwapchainResizeDispatcher() { return swapchainResizeDispatcher; }

    private:
        EventDispatcher<SwapchainResizeEvent> swapchainResizeDispatcher = { };

    };

    template<> inline EventSubscriptionID Swapchain::AddEventListener<SwapchainResizeEvent>(const EventCallback<SwapchainResizeEvent>& Callback) { return swapchainResizeDispatcher.Subscribe(Callback); }
    template<> inline bool Swapchain::RemoveEventListener<SwapchainResizeEvent>(const EventSubscriptionID ID) { return swapchainResizeDispatcher.Unsubscribe(ID); }

}
