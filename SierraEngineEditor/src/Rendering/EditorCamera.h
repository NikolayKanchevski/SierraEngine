//
// Created by Nikolay Kanchevski on 30.11.26.
//

#pragma once

#include "../../../SierraEngine/src/Scene/Components/Camera.h"
#include "../../../SierraEngine/src/Scene/Components/Transform.h"

namespace SierraEngine
{

    struct EditorCamera
    {
        Camera camera = { };
        Transform eye = { };
    };

}
