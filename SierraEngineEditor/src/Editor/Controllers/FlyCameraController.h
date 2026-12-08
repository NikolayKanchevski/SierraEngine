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
        FlyCameraController() = default;

        /* --- POLLING METHODS --- */
        void Control(const ApplicationFrame& applicationFrame, EditorCamera& editorCamera) override;

    };

}
