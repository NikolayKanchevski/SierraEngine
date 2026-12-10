//
// Created by Nikolay Kanchevski on 3.10.23.
//

#include "TouchManager.h"

namespace Sierra
{

    /* --- GETTER METHODS --- */

    bool TouchManager::TouchExists(const TouchID ID) const
    {
        const std::span<const Touch> touches = GetTouches();
        const auto iterator = std::ranges::find_if(touches, [ID](const Touch& touch) -> bool { return touch.GetID() == ID; });
        return iterator != touches.end();
    }

}
