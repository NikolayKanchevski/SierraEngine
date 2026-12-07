//
// Created by Nikolay Kanchevski on 25.11.26.
//

#include "DirectionalLight.h"

namespace SierraEngine
{

    /* --- SETTER METHODS --- */

    void DirectionalLight::SetColor(const ColorRGB<float32> givenColor) noexcept
    {
        color = givenColor;
    }

    void DirectionalLight::SetIntensity(const float32 givenIntensity) noexcept
    {
        intensity = givenIntensity;
    }

}