//
// Created by Nikolay Kanchevski on 12.11.24.
//

#include "MeshRenderer.h"

namespace SierraEngine
{

    /* --- CONSTRUCTORS --- */

    MeshRenderer::MeshRenderer(const MeshID givenMesh)
        : mesh(givenMesh)
    {

    }

    /* --- SETTER METHODS --- */

    void MeshRenderer::SetMesh(const MeshID givenMesh)
    {
        mesh = givenMesh;
    }

    void MeshRenderer::SetMaterial(const std::optional<MaterialID> givenMaterial)
    {
        material = givenMaterial;
    }

}