//
// Created by Nikolay Kanchevski on 25.12.26.
//

#pragma once

#include "../../Core/API.h"
#include "../../Rendering/Primitives/Mesh.h"

namespace SierraEngine
{

    namespace TangentGenerator
    {
        SIERRA_ENGINE_API void Generate(Mesh& outMesh);
    }

}
