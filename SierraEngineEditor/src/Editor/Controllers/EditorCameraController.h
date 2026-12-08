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
        virtual ~EditorCameraController() = default;

    protected:
        /* --- CONSTRUCTORS --- */
        EditorCameraController() = default;

        /* --- MOVE SEMANTICS --- */
        EditorCameraController(EditorCameraController&&) = default;
        EditorCameraController& operator=(EditorCameraController&&) = default;

        /* --- POLLING METHODS --- */
        static void Rotate(Transform& eye, f32x2 rotation);

    };

}
