//
// Created by Nikolay Kanchevski on 25.12.26.
//

#include "ShapeRenderer.h"

namespace SierraEngine
{

    /* --- SETTER METHODS --- */

    void ShapeRenderer::SetType(const ShapeType type, ArenaAllocator& arenaAllocator)
    {
        switch (type)
        {
            case ShapeType::Cube:
            {
                SetSettings(CubeGenerateInfo { }, arenaAllocator);
                break;
            }
            case ShapeType::Plane:
            {
                SetSettings(PlaneGenerateInfo { }, arenaAllocator);
                break;
            }
            case ShapeType::Sphere:
            {
                SetSettings(SphereGenerateInfo { }, arenaAllocator);
                break;
            }
            case ShapeType::Cylinder:
            {
                SetSettings(CylinderGenerateInfo { }, arenaAllocator);
                break;
            }
            case ShapeType::Torus:
            {
                SetSettings(TorusGenerateInfo { }, arenaAllocator);
                break;
            }
        }
    }

    void ShapeRenderer::SetSettings(const ShapeSettings& givenSettings, ArenaAllocator& arenaAllocator)
    {
        settings = givenSettings;

        Mesh generatedMesh = { };

        switch (GetType())
        {
            case ShapeType::Cube:
            {
                generatedMesh = PrimitiveGenerator::GenerateCube(std::get<CubeGenerateInfo>(settings), &bounds);
                break;
            }
            case ShapeType::Plane:
            {
                generatedMesh = PrimitiveGenerator::GeneratePlane(std::get<PlaneGenerateInfo>(settings), &bounds);
                break;
            }
            case ShapeType::Sphere:
            {
                generatedMesh = PrimitiveGenerator::GenerateSphere(std::get<SphereGenerateInfo>(settings), &bounds);
                break;
            }
            case ShapeType::Cylinder:
            {
                generatedMesh = PrimitiveGenerator::GenerateCylinder(std::get<CylinderGenerateInfo>(settings), &bounds);
                break;
            }
            case ShapeType::Torus:
            {
                generatedMesh = PrimitiveGenerator::GenerateTorus(std::get<TorusGenerateInfo>(settings), &bounds);
                break;
            }
        }

        // Geometry of the previous mesh stays in the arena, as it cannot free meshes
        mesh = arenaAllocator.CreateMesh(generatedMesh.vertices, generatedMesh.indices);
    }


    /* --- GETTER METHODS --- */

    ShapeType ShapeRenderer::GetType() const
    {
        if (std::holds_alternative<CubeGenerateInfo>(settings)) return ShapeType::Cube;
        if (std::holds_alternative<PlaneGenerateInfo>(settings)) return ShapeType::Plane;
        if (std::holds_alternative<SphereGenerateInfo>(settings)) return ShapeType::Sphere;
        if (std::holds_alternative<CylinderGenerateInfo>(settings)) return ShapeType::Cylinder;
        if (std::holds_alternative<TorusGenerateInfo>(settings)) return ShapeType::Torus;
        return ShapeType::Cube;
    }

}
