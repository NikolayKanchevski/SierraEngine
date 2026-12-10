//
// Created by Nikolay Kanchevski on 14.12.23.
//

#include "GameKitTouchManager.h"

namespace Sierra
{

    /* --- POLLING METHODS --- */

    void GameKitTouchManager::RegisterTouchPress(const Touch& touch)
    {
        if (std::ranges::contains(touches, touch))
            return;

        touches.emplace_back(touch);
        GetTouchPressDispatcher().DispatchEvent(touch);
    }

    void GameKitTouchManager::RegisterTouchMove(const TouchID ID, const f32x2 position)
    {
        const auto iterator = std::ranges::find_if(touches, [ID](const Touch& touch) -> bool { return touch.GetID() == ID; });
        if (iterator == touches.end()) return;

        *iterator = Touch({
            .ID = iterator->GetID(),
            .type = TouchType::Press,
            .tapTime = iterator->GetTapTime(),
            .force = iterator->GetForce(),
            .position = position,
            .lastPosition = iterator->GetPosition()
        });
        GetTouchMoveDispatcher().DispatchEvent(*iterator);
    }

    void GameKitTouchManager::RegisterTouchRelease(TouchID ID)
    {
        const auto iterator = std::ranges::find_if(touches, [ID](const Touch& touch) -> bool { return touch.GetID() == ID; });
        if (iterator == touches.end()) return;

        *iterator = Touch({
            .ID = iterator->GetID(),
            .type = TouchType::Release,
            .tapTime = iterator->GetTapTime(),
            .force = iterator->GetForce(),
            .position = iterator->GetPosition(),
            .lastPosition = iterator->GetLastPosition()
        });
        GetTouchReleaseDispatcher().DispatchEvent(*iterator);
    }

    /* --- POLLING METHODS --- */

    void GameKitTouchManager::Update(const android_input_buffer& inputBuffer)
    {
        std::erase_if(touches, [](const Touch& touch) -> bool { return touch.GetType() == TouchType::Release; });
    }

}