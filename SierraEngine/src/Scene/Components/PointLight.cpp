//
// Created by Nikolay Kanchevski on 25.11.26.
//

#include "PointLight.h"

namespace SierraEngine
{

    /* --- SETTER METHODS --- */

    void PointLight::SetColor(const f32x3 givenColor) noexcept
    {
        color = givenColor;
    }

    void PointLight::SetIntensity(const f32 givenIntensity) noexcept
    {
        intensity = givenIntensity;
    }

    void PointLight::SetRadius(const f32 givenRadius) noexcept
    {
        radius = givenRadius;
    }

}