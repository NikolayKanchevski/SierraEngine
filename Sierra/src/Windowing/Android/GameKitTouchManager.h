//
// Created by Nikolay Kanchevski on 14.12.23.
//

#pragma once

#include "../TouchManager.h"

#include "../../Platform/Android/GameKitContext.h"

namespace Sierra
{

    class SIERRA_API GameKitTouchManager final : public TouchManager
    {
    public:
        /* --- CONSTRUCTORS --- */
        GameKitTouchManager() = default;

        /* --- POLLING METHODS --- */
        void RegisterTouchPress(const Touch& touch) override;
        void RegisterTouchMove(TouchID touch, f32x2 position) override;
        void RegisterTouchRelease(TouchID ID) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::span<const Touch> GetTouches() const override { return touches; }
        [[nodiscard]] WindowingBackendType GetBackendType() const override { return WindowingBackendType::GameKit; }

    private:
        std::vector<Touch> touches = { };

        friend class GameKitWindow;
        void Update(const android_input_buffer& inputBuffer);

    };

}