//
// Created by Nikolay Kanchevski on 3.10.23.
//

#pragma once

#include "WindowingBackendType.h"

#include "CursorEvents.h"
#include "../Events/EventDispatcher.hpp"

namespace Sierra
{

    /* --- CONCEPTS --- */
    template<typename T>
    concept CursorEventType = std::is_base_of_v<CursorEvent, T> && !std::is_same_v<CursorEvent, std::decay_t<T>>;

    class SIERRA_API CursorManager
    {
    public:
        /* --- TYPE DEFINITIONS --- */
        template<CursorEventType EventType>
        using EventCallback = std::function<bool(const EventType&)>;

        /* --- POLLING METHODS --- */
        virtual void RegisterCursorMove(i32x2 position) = 0;

        /* --- SETTER METHODS --- */
        virtual void SetCursorVisibility(bool visible) = 0;
        virtual void SetCursorPosition(i32x2 position) = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual bool IsCursorVisible() const = 0;
        [[nodiscard]] virtual i32x2 GetCursorPosition() const = 0;
        [[nodiscard]] virtual f32x2 GetCursorDelta() const = 0;
        [[nodiscard]] virtual WindowingBackendType GetBackendType() const = 0;

        /* --- EVENTS --- */
        template<CursorEventType EventType>
        EventSubscriptionID AddEventListener(const EventCallback<EventType>&);

        template<CursorEventType EventType>
        bool RemoveEventListener(EventSubscriptionID);

        /* --- COPY SEMANTICS --- */
        CursorManager(const CursorManager&) = delete;
        CursorManager& operator=(const CursorManager&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~CursorManager() = default;

    protected:
        /* --- CONSTRUCTORS --- */
        CursorManager() = default;

        /* --- GETTER METHODS --- */
        [[nodiscard]] EventDispatcher<CursorMoveEvent>& GetCursorMoveDispatcher() { return cursorMoveDispatcher; }

    private:
        EventDispatcher<CursorMoveEvent> cursorMoveDispatcher = { };

    };

    template<> inline EventSubscriptionID CursorManager::AddEventListener<CursorMoveEvent>(const EventCallback<CursorMoveEvent>& Callback) { return cursorMoveDispatcher.Subscribe(Callback); }
    template<> inline bool CursorManager::RemoveEventListener<CursorMoveEvent>(const EventSubscriptionID ID) { return cursorMoveDispatcher.Unsubscribe(ID); }

}
