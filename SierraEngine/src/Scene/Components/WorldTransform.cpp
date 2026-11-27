//
// Created by Nikolay Kanchevski on 26.11.26.
//

#include "WorldTransform.h"

namespace SierraEngine
{

    /* --- SETTER METHODS --- */

    void WorldTransform::SetMatrix(const Matrix4x4& givenMatrix) noexcept
    {
        matrix = givenMatrix;
    }

}