//
// Created by Nikolay Kanchevski on 15.08.23.
//

#pragma once

#include "Screen.h"
#include "WindowEvents.h"
#include "../Utilities/Dimensions.h"

#include "CursorManager.h"
#include "InputManager.h"
#include "TouchManager.h"

namespace Sierra
{

    enum class [[nodiscard]] WindowResult : u8
    {
        Unknown,
        Success,
        InvalidCreateInfo,
        UnsupportedFeature
    };

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API std::string_view WindowResultToString(WindowResult result);

    struct WindowCreateInfo
    {
        std::string_view title = "Window";
        Dimensions2D dimensions = { 1280, 780 };

        bool resizable = false;
        bool maximize = false;
        f32 opacity = 1.0f;
    };

    enum class WindowFocusRequestType : bool
    {
        Informational,
        Critical
    };

    /* --- CONCEPTS --- */
    template<typename T>
    concept WindowEventType = std::is_base_of_v<WindowEvent, T> && !std::is_same_v<WindowEvent, std::decay_t<T>>;

    class SIERRA_API Window
    {
    public:
        /* --- TYPE DEFINITIONS --- */
        template<WindowEventType EventType>
        using EventCallback = std::function<bool(const EventType&)>;

        /* --- POLLING METHODS --- */
        virtual void Update() = 0;
        virtual void Minimize() = 0;
        virtual void Maximize() = 0;
        virtual void Restore() = 0;
        virtual void Show() = 0;
        virtual void Hide() = 0;
        virtual void RequestFocus(WindowFocusRequestType requestType) = 0;
        virtual void Focus() = 0;
        virtual void Close() = 0;

        /* --- SETTER METHODS --- */
        virtual void SetTitle(std::string_view title) = 0;
        virtual void SetPosition(i32x2 position) = 0;
        virtual void SetSize(Dimensions2D size) = 0;
        virtual void SetSizeLimits(Dimensions2D minimumSize, Dimensions2D maximumSize) = 0;
        virtual void SetAspectRatio(u32 numerator, u32 denominator) = 0;
        virtual void SetOpacity(f32 opacity) = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual std::string GetTitle() const = 0;
        [[nodiscard]] virtual i32x2 GetPosition() const = 0;
        [[nodiscard]] virtual f32 GetOpacity() const = 0;
        [[nodiscard]] virtual f32 GetScaling() const = 0;

        [[nodiscard]] u32 GetWidth() const;
        [[nodiscard]] u32 GetHeight() const;
        [[nodiscard]] virtual Dimensions2D GetDimensions() const = 0;

        [[nodiscard]] u32 GetFramebufferWidth() const;
        [[nodiscard]] u32 GetFramebufferHeight() const;
        [[nodiscard]] virtual Dimensions2D GetFramebufferDimensions() const = 0;

        [[nodiscard]] virtual bool IsVisible() const = 0;
        [[nodiscard]] virtual bool IsTransparent() const = 0;
        [[nodiscard]] virtual bool IsMinimized() const = 0;
        [[nodiscard]] virtual bool IsMaximized() const = 0;
        [[nodiscard]] virtual bool IsFocused() const = 0;
        [[nodiscard]] virtual bool IsClosed() const = 0;

        [[nodiscard]] virtual InputManager* GetInputManager() = 0;
        [[nodiscard]] virtual const InputManager* GetInputManager() const = 0;

        [[nodiscard]] virtual CursorManager* GetCursorManager() = 0;
        [[nodiscard]] virtual const CursorManager* GetCursorManager() const = 0;

        [[nodiscard]] virtual TouchManager* GetTouchManager() = 0;
        [[nodiscard]] virtual const TouchManager* GetTouchManager() const = 0;

        [[nodiscard]] virtual WindowingBackendType GetBackendType() const = 0;

        /* --- EVENTS --- */
        template<WindowEventType EventType>
        EventSubscriptionID AddEventListener(const EventCallback<EventType>&);

        template<WindowEventType EventType>
        bool RemoveEventListener(EventSubscriptionID);

        /* --- COPY SEMANTICS --- */
        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~Window() = default;

    protected:
        /* --- CONSTRUCTORS --- */
        Window() = default;

        /* --- GETTER METHODS --- */
        [[nodiscard]] EventDispatcher<WindowMoveEvent>& GetWindowMoveDispatcher() { return windowMoveDispatcher; }
        [[nodiscard]] EventDispatcher<WindowResizeEvent>& GetWindowResizeDispatcher() { return windowResizeDispatcher; }
        [[nodiscard]] EventDispatcher<WindowFocusEvent>& GetWindowFocusDispatcher() { return windowFocusDispatcher; }
        [[nodiscard]] EventDispatcher<WindowMinimizeEvent>& GetWindowMinimizeDispatcher() { return windowMinimizeDispatcher; }
        [[nodiscard]] EventDispatcher<WindowMaximizeEvent>& GetWindowMaximizeDispatcher() { return windowMaximizeDispatcher; }
        [[nodiscard]] EventDispatcher<WindowCloseEvent>& GetWindowCloseDispatcher() { return windowCloseDispatcher; }

    private:
        EventDispatcher<WindowMoveEvent> windowMoveDispatcher = { };
        EventDispatcher<WindowResizeEvent> windowResizeDispatcher = { };
        EventDispatcher<WindowFocusEvent> windowFocusDispatcher = { };
        EventDispatcher<WindowMinimizeEvent> windowMinimizeDispatcher = { };
        EventDispatcher<WindowMaximizeEvent> windowMaximizeDispatcher = { };
        EventDispatcher<WindowCloseEvent> windowCloseDispatcher = { };

    };

    template<> inline EventSubscriptionID Window::AddEventListener<WindowMoveEvent>(const EventCallback<WindowMoveEvent>& Callback) { return windowMoveDispatcher.Subscribe(Callback); }
    template<> inline bool Window::RemoveEventListener<WindowMoveEvent>(const EventSubscriptionID ID) { return windowMoveDispatcher.Unsubscribe(ID); }

    template<> inline EventSubscriptionID Window::AddEventListener<WindowResizeEvent>(const EventCallback<WindowResizeEvent>& Callback) { return windowResizeDispatcher.Subscribe(Callback); }
    template<> inline bool Window::RemoveEventListener<WindowResizeEvent>(const EventSubscriptionID ID) { return windowResizeDispatcher.Unsubscribe(ID); }

    template<> inline EventSubscriptionID Window::AddEventListener<WindowFocusEvent>(const EventCallback<WindowFocusEvent>& Callback) { return windowFocusDispatcher.Subscribe(Callback); }
    template<> inline bool Window::RemoveEventListener<WindowFocusEvent>(const EventSubscriptionID ID) { return windowFocusDispatcher.Unsubscribe(ID); }

    template<> inline EventSubscriptionID Window::AddEventListener<WindowMinimizeEvent>(const EventCallback<WindowMinimizeEvent>& Callback) { return windowMinimizeDispatcher.Subscribe(Callback); }
    template<> inline bool Window::RemoveEventListener<WindowMinimizeEvent>(const EventSubscriptionID ID) { return windowMinimizeDispatcher.Unsubscribe(ID); }

    template<> inline EventSubscriptionID Window::AddEventListener<WindowMaximizeEvent>(const EventCallback<WindowMaximizeEvent>& Callback) { return windowMaximizeDispatcher.Subscribe(Callback); }
    template<> inline bool Window::RemoveEventListener<WindowMaximizeEvent>(const EventSubscriptionID ID) { return windowMaximizeDispatcher.Unsubscribe(ID); }

    template<> inline EventSubscriptionID Window::AddEventListener<WindowCloseEvent>(const EventCallback<WindowCloseEvent>& Callback) { return windowCloseDispatcher.Subscribe(Callback); }
    template<> inline bool Window::RemoveEventListener<WindowCloseEvent>(const EventSubscriptionID ID) { return windowCloseDispatcher.Unsubscribe(ID); }

}
