//
// Created by Nikolay Kanchevski on 12.11.24.
//

#include "MeshRenderer.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    MeshRenderer::MeshRenderer(const MeshView& mesh) noexcept
        : mesh(mesh)
    {

    }

    /* --- SETTER METHODS --- */

    void MeshRenderer::SetAlbedoColor(const ColorRGB givenAlbedoColor) noexcept
    {
        albedoColor = givenAlbedoColor;
    }

    void MeshRenderer::SetSpecularStrength(const float32 givenSpecularStrength) noexcept
    {
        specularStrength = givenSpecularStrength;
    }

    void MeshRenderer::SetShininess(const float32 givenShininess) noexcept
    {
        shininess = givenShininess;
    }

}