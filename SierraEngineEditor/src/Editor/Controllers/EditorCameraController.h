//
// Created by Nikolay Kanchevski on 30.11.26.
//

#pragma once

#include "../../Core/ApplicationFrame.h"
#include "../../Rendering/EditorCamera.h"

namespace SierraEngine
{

    class EditorCameraController
    {
    public:
        /* --- POLLING METHODS --- */
        virtual void Control(const ApplicationFrame& applicationFrame, EditorCamera& editorCamera) = 0;

        /* --- COPY SEMANTICS --- */
        EditorCameraController(const EditorCameraController&) = delete;
        EditorCameraController& operator=(const EditorCameraController&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~EditorCameraController() noexcept = default;

    protected:
        /* --- CONSTRUCTORS --- */
        EditorCameraController() noexcept = default;

        /* --- POLLING METHODS --- */
        static void Rotate(Transform& eye, Vector2 rotation);

        /* --- MOVE SEMANTICS --- */
        EditorCameraController(EditorCameraController&&) noexcept = default;
        EditorCameraController& operator=(EditorCameraController&&) noexcept = default;

    };

}
