//
// Created by Nikolay Kanchevski on 30.11.26.
//

#pragma once

#include "EditorCameraController.h"

namespace SierraEngine
{

    struct OrbitCameraControllerCreateInfo
    {
        f32 distance = 10.0f;
    };

    class OrbitCameraController final : public EditorCameraController
    {
    public:
        /* --- CONSTRUCTORS --- */
        OrbitCameraController() = default;
        explicit OrbitCameraController(const OrbitCameraControllerCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Control(const ApplicationFrame& applicationFrame, EditorCamera& editorCamera) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] f32 GetDistance() const { return distance; }

    private:
        f32 distance = 10.0f;

    };

}
