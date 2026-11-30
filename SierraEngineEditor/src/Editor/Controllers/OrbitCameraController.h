//
// Created by Nikolay Kanchevski on 30.11.26.
//

#pragma once

#include "EditorCameraController.h"

namespace SierraEngine
{

    struct OrbitCameraControllerCreateInfo
    {
        float32 distance = 10.0f;
    };

    class OrbitCameraController final : public EditorCameraController
    {
    public:
        /* --- CONSTRUCTORS --- */
        OrbitCameraController() noexcept = default;
        explicit OrbitCameraController(const OrbitCameraControllerCreateInfo& createInfo) noexcept;

        /* --- POLLING METHODS --- */
        void Control(const ApplicationFrame& applicationFrame, EditorCamera& editorCamera) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] float32 GetDistance() const noexcept { return distance; }

        /* --- COPY SEMANTICS --- */
        OrbitCameraController(const OrbitCameraController&) = delete;
        OrbitCameraController& operator=(const OrbitCameraController&) = delete;

        /* --- MOVE SEMANTICS --- */
        OrbitCameraController(OrbitCameraController&&) noexcept = default;
        OrbitCameraController& operator=(OrbitCameraController&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~OrbitCameraController() noexcept override = default;

    private:
        float32 distance = 10.0f;

    };

}
