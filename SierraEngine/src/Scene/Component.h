//
// Created by Nikolay Kanchevski on 22.04.24.
//

#pragma once

#include "../Core/API.h"

namespace SierraEngine
{

    class SIERRA_ENGINE_API Component;
    template<typename T> concept ComponentType = std::is_base_of_v<Component, T> && !std::is_same_v<Component, std::decay_t<T>> && requires { T::GetName(); };

    class SIERRA_ENGINE_API Component
    {
    public:
        /* --- SETTER METHODS --- */
        void SetEnabled(bool enabled);

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsEnabled() const { return enabled; }

    protected:
        /* --- CONSTRUCTORS --- */
        Component() = default;

    private:
        bool enabled = true;

    };
}
