//
// Created by Nikolay Kanchevski on 30.11.26.
//

#pragma once

#include "EditorCameraController.h"

namespace SierraEngine
{

    class FlyCameraController final : public EditorCameraController
    {
    public:
        /* --- CONSTRUCTORS --- */
        FlyCameraController() noexcept = default;

        /* --- POLLING METHODS --- */
        void Control(const ApplicationFrame& applicationFrame, EditorCamera& editorCamera) override;

        /* --- COPY SEMANTICS --- */
        FlyCameraController(const FlyCameraController&) = delete;
        FlyCameraController& operator=(const FlyCameraController&) = delete;

        /* --- MOVE SEMANTICS --- */
        FlyCameraController(FlyCameraController&&) noexcept = default;
        FlyCameraController& operator=(FlyCameraController&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~FlyCameraController() noexcept override = default;

    };

}
