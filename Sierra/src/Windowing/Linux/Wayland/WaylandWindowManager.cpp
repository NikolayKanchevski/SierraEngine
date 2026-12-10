//
// Created by Nikolay Kanchevski on 12.11.26.
//

#include "WaylandWindowManager.h"

#include "WaylandWindow.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    WaylandWindowManager::WaylandWindowManager(const WaylandWindowManagerCreateInfo& createInfo)
        : waylandContext(createInfo.waylandContext)
    {

    }

    /* --- POLLING METHODS --- */

    void WaylandWindowManager::EnumerateScreens(const ScreenEnumerationPredicate& Predicate) const
    {
        for (const std::unique_ptr<WaylandScreen>& screen : waylandContext.GetScreens())
        {
            Predicate(*screen);
        }
    }

    /* --- GETTER METHODS --- */

    const Screen& WaylandWindowManager::GetWindowScreen(const Window& window) const
    {
        const WaylandWindow& waylandWindow = static_cast<const WaylandWindow&>(window);

        // NOTE: Window is not on any screen, until compositor has presented it for the first time
        const WaylandScreen* const screen = waylandWindow.GetScreen();
        return screen != nullptr ? *screen : GetPrimaryScreen();
    }

}
