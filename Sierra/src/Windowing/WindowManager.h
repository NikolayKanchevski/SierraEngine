//
// Created by Nikolay Kanchevski on 10.2.26.
//

#pragma once

#include "Window.h"
#include "WindowingBackendType.h"

namespace Sierra
{

    class SIERRA_API WindowManager
    {
    public:
        /* --- TYPE DEFINITIONS --- */
        using ScreenEnumerationPredicate = std::function<void(const Screen&)>;

        /* --- POLLING METHODS --- */
        virtual WindowResult CreateWindow(const WindowCreateInfo& createInfo, std::unique_ptr<Window>& outWindow) const;

        [[nodiscard]] virtual const Screen& GetPrimaryScreen() const = 0;
        [[nodiscard]] virtual const Screen& GetWindowScreen(const Window& window) const = 0;
        virtual void EnumerateScreens(const ScreenEnumerationPredicate& Predicate) const = 0;

        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual WindowingBackendType GetBackendType() const = 0;

        /* --- COPY SEMANTICS --- */
        WindowManager(const WindowManager&) = delete;
        WindowManager& operator=(const WindowManager&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~WindowManager() = default;

    protected:
        /* --- CONSTRUCTORS --- */
        WindowManager() = default;

    };

}