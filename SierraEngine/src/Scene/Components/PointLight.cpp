//
// Created by Nikolay Kanchevski on 25.11.26.
//

#include "PointLight.h"

namespace SierraEngine
{

    /* --- SETTER METHODS --- */

    void PointLight::SetColor(const ColorRGB<float32> givenColor) noexcept
    {
        color = givenColor;
    }

    void PointLight::SetIntensity(const float32 givenIntensity) noexcept
    {
        intensity = givenIntensity;
    }

    void PointLight::SetRadius(const float32 givenRadius) noexcept
    {
        radius = givenRadius;
    }

}