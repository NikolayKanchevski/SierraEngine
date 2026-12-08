//
// Created by Nikolay Kanchevski on 25.11.26.
//

#include "DirectionalLight.h"

namespace SierraEngine
{

    /* --- SETTER METHODS --- */

    void DirectionalLight::SetColor(const f32x3 givenColor) noexcept
    {
        color = givenColor;
    }

    void DirectionalLight::SetIntensity(const f32 givenIntensity) noexcept
    {
        intensity = givenIntensity;
    }

}