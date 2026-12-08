//
// Created by Nikolay Kanchevski on 16.09.23.
//

#pragma once

#include "WindowingBackendType.h"

#include "InputEvents.h"
#include "../Events/EventDispatcher.hpp"

namespace Sierra
{

    /* --- CONCEPTS --- */
    template<typename T>
    concept InputEventType = std::is_base_of_v<InputEvent, T> && !std::is_same_v<InputEvent, std::decay_t<T>>;

    class SIERRA_API InputManager
    {
    public:
        /* --- TYPE DEFINITIONS --- */
        template<InputEventType EventType>
        using EventCallback = std::function<bool(const EventType&)>;

        /* --- POLLING METHODS --- */
        virtual void RegisterKeyPress(Key key) = 0;
        virtual void RegisterKeyRelease(Key key) = 0;

        virtual void RegisterMouseButtonPress(MouseButton mouseButton) = 0;
        virtual void RegisterMouseButtonRelease(MouseButton mouseButton) = 0;
        virtual void RegisterMouseScroll(f32x2 scroll) = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual bool IsKeyPressed(Key key) const = 0;
        [[nodiscard]] virtual bool IsKeyHeld(Key key) const = 0;
        [[nodiscard]] virtual bool IsKeyReleased(Key key) const = 0;
        [[nodiscard]] virtual bool IsKeyResting(Key key) const = 0;

        [[nodiscard]] bool IsKeyCombinationPressed(std::span<const Key> keys) const;
        [[nodiscard]] bool IsKeyCombinationHeld(std::span<const Key> keys) const;

        [[nodiscard]] virtual bool IsMouseButtonPressed(MouseButton mouseButton) const = 0;
        [[nodiscard]] virtual bool IsMouseButtonHeld(MouseButton mouseButton) const = 0;
        [[nodiscard]] virtual bool IsMouseButtonReleased(MouseButton mouseButton) const = 0;
        [[nodiscard]] virtual bool IsMouseButtonResting(MouseButton mouseButton) const = 0;
        [[nodiscard]] virtual f32x2 GetMouseScroll() const = 0;

        [[nodiscard]] virtual WindowingBackendType GetBackendType() const = 0;

        /* --- EVENTS --- */
        template<InputEventType EventType>
        EventSubscriptionID AddEventListener(const EventCallback<EventType>&);

        template<InputEventType EventType>
        bool RemoveEventListener(EventSubscriptionID);

        /* --- COPY SEMANTICS --- */
        InputManager(const InputManager&) = delete;
        InputManager& operator=(const InputManager&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~InputManager() = default;

    protected:
        /* --- CONSTRUCTORS --- */
        InputManager() = default;

        /* --- TYPES --- */
        enum class InputAction : bool
        {
            Release = false,
            Press = true
        };

        /* --- CONSTANTS --- */
        constexpr static u32 KEY_COUNT = static_cast<u32>(Key::RightSystem) + 1;
        constexpr static u32 MOUSE_BUTTON_COUNT = static_cast<u32>(MouseButton::Extra2) + 1;

        /* --- GETTER METHODS --- */
        [[nodiscard]] constexpr static u32 GetKeyIndex(const Key key) { return static_cast<u32>(key); }
        [[nodiscard]] constexpr static u32 GetMouseButtonIndex(const MouseButton mouseButton) { return static_cast<u32>(mouseButton); }

        [[nodiscard]] EventDispatcher<KeyPressEvent>& GetKeyPressDispatcher() { return keyPressDispatcher; }
        [[nodiscard]] EventDispatcher<KeyReleaseEvent>& GetKeyReleaseDispatcher() { return keyReleaseDispatcher; }

        [[nodiscard]] EventDispatcher<MouseButtonPressEvent>& GetMouseButtonPressDispatcher() { return mouseButtonPressDispatcher; }
        [[nodiscard]] EventDispatcher<MouseButtonReleaseEvent>& GetMouseButtonReleaseDispatcher() { return mouseButtonReleaseDispatcher; }
        [[nodiscard]] EventDispatcher<MouseScrollEvent>& GetMouseScrollDispatcher() { return mouseScrollDispatcher; }

    private:
        EventDispatcher<KeyPressEvent> keyPressDispatcher = { };
        EventDispatcher<KeyReleaseEvent> keyReleaseDispatcher = { };

        EventDispatcher<MouseButtonPressEvent> mouseButtonPressDispatcher = { };
        EventDispatcher<MouseButtonReleaseEvent> mouseButtonReleaseDispatcher = { };
        EventDispatcher<MouseScrollEvent> mouseScrollDispatcher = { };

        [[nodiscard]] bool IsMouseButtonCombinationPressedImplementation(const std::initializer_list<MouseButton>& mouseButtons) const;
        [[nodiscard]] bool IsMouseButtonCombinationHeldImplementation(const std::initializer_list<MouseButton>& mouseButtons) const;

    };

    template<> inline EventSubscriptionID InputManager::AddEventListener<KeyPressEvent>(const EventCallback<KeyPressEvent>& Callback) { return keyPressDispatcher.Subscribe(Callback); }
    template<> inline bool InputManager::RemoveEventListener<KeyPressEvent>(const EventSubscriptionID ID) { return keyPressDispatcher.Unsubscribe(ID); }

    template<> inline EventSubscriptionID InputManager::AddEventListener<KeyReleaseEvent>(const EventCallback<KeyReleaseEvent>& Callback) { return keyReleaseDispatcher.Subscribe(Callback); }
    template<> inline bool InputManager::RemoveEventListener<KeyReleaseEvent>(const EventSubscriptionID ID) { return keyReleaseDispatcher.Unsubscribe(ID); }

    template<> inline EventSubscriptionID InputManager::AddEventListener<MouseButtonPressEvent>(const EventCallback<MouseButtonPressEvent>& Callback) { return mouseButtonPressDispatcher.Subscribe(Callback); }
    template<> inline bool InputManager::RemoveEventListener<MouseButtonPressEvent>(const EventSubscriptionID ID) { return mouseButtonPressDispatcher.Unsubscribe(ID); }

    template<> inline EventSubscriptionID InputManager::AddEventListener<MouseButtonReleaseEvent>(const EventCallback<MouseButtonReleaseEvent>& Callback) { return mouseButtonReleaseDispatcher.Subscribe(Callback); }
    template<> inline bool InputManager::RemoveEventListener<MouseButtonReleaseEvent>(const EventSubscriptionID ID) { return mouseButtonReleaseDispatcher.Unsubscribe(ID); }

    template<> inline EventSubscriptionID InputManager::AddEventListener<MouseScrollEvent>(const EventCallback<MouseScrollEvent>& Callback) { return mouseScrollDispatcher.Subscribe(Callback); }
    template<> inline bool InputManager::RemoveEventListener<MouseScrollEvent>(const EventSubscriptionID ID) { return mouseScrollDispatcher.Unsubscribe(ID); }

}
