//
// Created by Nikolay Kanchevski on 26.11.26.
//

#include "WorldTransform.h"

namespace SierraEngine
{

    /* --- SETTER METHODS --- */

    void WorldTransform::SetMatrix(const f32x4x4& givenMatrix) noexcept
    {
        matrix = givenMatrix;
    }

}