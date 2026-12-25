//
// Created by Nikolay Kanchevski on 30.11.26.
//

#include "YAMLSceneSerializer.h"

#include <Sierra/src/Memory/WriteStream.h>
#include <Sierra/src/Utilities/RNG.h>
#include <SierraEngine/src/Scene/Components/Camera.h>
#include <SierraEngine/src/Scene/Components/DirectionalLight.h>
#include <SierraEngine/src/Scene/Components/MeshRenderer.h>
#include <SierraEngine/src/Scene/Components/PointLight.h>
#include <SierraEngine/src/Scene/Components/ShapeRenderer.h>
#include <SierraEngine/src/Scene/Components/Relationship.h>
#include <SierraEngine/src/Scene/Components/Tag.h>

#include "../../Formats/YAML.h"

namespace SierraEngine
{

    namespace
    {
        std::string_view ProjectionTypeToString(const ProjectionType projectionType)
        {
            switch (projectionType)
            {
                case ProjectionType::Perspective:       return "Perspective";
                case ProjectionType::Orthographic:      return "Orthographic";
            }

            std::unreachable();
        }

        std::string_view ShapeTypeToString(const ShapeType type)
        {
            switch (type)
            {
                case ShapeType::Cube:           return "Cube";
                case ShapeType::Plane:          return "Plane";
                case ShapeType::Sphere:         return "Sphere";
                case ShapeType::Cylinder:       return "Cylinder";
                case ShapeType::Torus:          return "Torus";
            }

            std::unreachable();
        }

        // Unlike YAML::SerializeNumeric(), floats are written in full, so that transforms come back exactly as they were
        void SerializeFloat(ryml::NodeRef node, const f32 value)
        {
            node.save(SR_FORMAT("{0}", value));
            node.set_val_style(ryml::VAL_PLAIN);
        }

        void SerializeFloatVector(ryml::NodeRef node, const f32x3 value)
        {
            node.set_seq();
            node.set_container_style(ryml::FLOW_SL | ryml::FLOW_SPC);

            for (size i = 0; i < f32x3::length(); i++)
            {
                ryml::NodeRef child = node.append_child();
                child.save(SR_FORMAT("{0}", value[i]));
                child.set_val_style(ryml::VAL_PLAIN);
            }
        }

        ryml::NodeRef SerializeComponent(ryml::NodeRef entityNode, const ryml::csubstr key, const bool enabled)
        {
            ryml::NodeRef componentNode = entityNode[key];
            componentNode.set_map();

            YAML::SerializeNumeric(componentNode["enabled"], enabled);
            return componentNode;
        }

        void SerializeShapeSettings(ryml::NodeRef node, const ShapeRenderer& shapeRenderer)
        {
            switch (shapeRenderer.GetType())
            {
                case ShapeType::Cube:
                {
                    SerializeFloat(node["size"], std::get<CubeGenerateInfo>(shapeRenderer.GetSettings()).size);
                    break;
                }
                case ShapeType::Plane:
                {
                    const auto& generateInfo = std::get<PlaneGenerateInfo>(shapeRenderer.GetSettings());
                    SerializeFloat(node["width"], generateInfo.width);
                    SerializeFloat(node["length"], generateInfo.length);
                    break;
                }
                case ShapeType::Sphere:
                {
                    const auto& generateInfo = std::get<SphereGenerateInfo>(shapeRenderer.GetSettings());
                    SerializeFloat(node["radius"], generateInfo.radius);
                    YAML::SerializeNumeric(node["segmentCount"], generateInfo.segmentCount);
                    YAML::SerializeNumeric(node["ringCount"], generateInfo.ringCount);
                    break;
                }
                case ShapeType::Cylinder:
                {
                    const auto& generateInfo = std::get<CylinderGenerateInfo>(shapeRenderer.GetSettings());
                    SerializeFloat(node["radius"], generateInfo.radius);
                    SerializeFloat(node["height"], generateInfo.height);
                    YAML::SerializeNumeric(node["segmentCount"], generateInfo.segmentCount);
                    break;
                }
                case ShapeType::Torus:
                {
                    const auto& generateInfo = std::get<TorusGenerateInfo>(shapeRenderer.GetSettings());
                    SerializeFloat(node["majorRadius"], generateInfo.majorRadius);
                    SerializeFloat(node["minorRadius"], generateInfo.minorRadius);
                    YAML::SerializeNumeric(node["majorSegmentCount"], generateInfo.majorSegmentCount);
                    YAML::SerializeNumeric(node["minorSegmentCount"], generateInfo.minorSegmentCount);
                    break;
                }
            }
        }

        void SerializeEntity(ryml::NodeRef entitiesNode, const Scene& scene, const EntityID entity, const std::optional<EntityID> parentID)
        {
            ryml::NodeRef entityNode = entitiesNode.append_child();
            entityNode.set_map();

            YAML::SerializeNumeric(entityNode["ID"], std::to_underlying(entity));
            if (parentID.has_value()) YAML::SerializeNumeric(entityNode["parent"], std::to_underlying(*parentID));

            YAML::SerializeString(entityNode["tag"], scene.GetComponent<Tag>(entity)->tag);
            entityNode["tag"].set_val_style(ryml::VAL_DQUO);

            if (const Transform* transform = scene.GetComponent<Transform>(entity); transform != nullptr)
            {
                ryml::NodeRef node = entityNode["transform"];
                node.set_map();

                SerializeFloatVector(node["position"], transform->position);
                SerializeFloatVector(node["rotation"], transform->rotation);
                SerializeFloatVector(node["scale"], transform->scale);
            }

            if (const Camera* camera = scene.GetComponent<Camera>(entity); camera != nullptr)
            {
                ryml::NodeRef node = SerializeComponent(entityNode, "camera", camera->enabled);
                YAML::SerializeEnum(node["projection"], camera->projectionType, ProjectionTypeToString);
                SerializeFloat(node["nearClip"], camera->nearClip);
                SerializeFloat(node["farClip"], camera->farClip);
                SerializeFloat(node["fieldOfView"], camera->fieldOfView);
            }

            if (const MeshRenderer* meshRenderer = scene.GetComponent<MeshRenderer>(entity); meshRenderer != nullptr)
            {
                ryml::NodeRef node = SerializeComponent(entityNode, "meshRenderer", meshRenderer->enabled);

                YAML::SerializeNumeric(node["mesh"], std::to_underlying(meshRenderer->mesh));

                // Meshes without a material leave it out, so default material is used for them
                if (const std::optional<MaterialID> material = meshRenderer->material; material.has_value()) YAML::SerializeNumeric(node["material"], std::to_underlying(*material));
            }

            if (const ShapeRenderer* shapeRenderer = scene.GetComponent<ShapeRenderer>(entity); shapeRenderer != nullptr)
            {
                ryml::NodeRef node = SerializeComponent(entityNode, "shapeRenderer", shapeRenderer->enabled);
                YAML::SerializeEnum(node["type"], shapeRenderer->GetType(), ShapeTypeToString);
                SerializeShapeSettings(node, *shapeRenderer);

                if (const std::optional<MaterialID> material = shapeRenderer->material; material.has_value()) YAML::SerializeNumeric(node["material"], std::to_underlying(*material));
            }

            if (const DirectionalLight* directionalLight = scene.GetComponent<DirectionalLight>(entity); directionalLight != nullptr)
            {
                ryml::NodeRef node = SerializeComponent(entityNode, "directionalLight", directionalLight->enabled);
                SerializeFloatVector(node["color"], directionalLight->color);
                SerializeFloat(node["intensity"], directionalLight->intensity);
            }

            if (const PointLight* pointLight = scene.GetComponent<PointLight>(entity); pointLight != nullptr)
            {
                ryml::NodeRef node = SerializeComponent(entityNode, "pointLight", pointLight->enabled);
                SerializeFloatVector(node["color"], pointLight->color);
                SerializeFloat(node["intensity"], pointLight->intensity);
                SerializeFloat(node["radius"], pointLight->radius);
            }

            // Parents come before their children, so importing them in order can parent every entity as it is created
            const Relationship& relationship = *scene.GetComponent<const Relationship>(entity);
            for (const EntityID child : relationship.children)
            {
                SerializeEntity(entitiesNode, scene, child, entity);
            }
        }
    }

    /* --- POLLING METHODS --- */

    std::optional<SerializedScene> YAMLSceneSerializer::Serialize(const SceneSerializeInfo& serializeInfo, SceneID& outID) const
    {
        ryml::Tree tree = { };
        outID = SceneID(Sierra::RNG().Random<std::underlying_type_t<SceneID>>());

        ryml::NodeRef rootNode = tree.rootref();
        rootNode.set_map();

        SerializeID(rootNode, std::to_underlying(outID));
        SerializeMetadata(rootNode, serializeInfo.metadata);

        ryml::NodeRef entitiesNode = rootNode["entities"];
        entitiesNode.set_seq();
        for (const EntityID rootEntityID : serializeInfo.scene.GetRootEntities())
        {
            SerializeEntity(entitiesNode, serializeInfo.scene, rootEntityID, std::nullopt);
        }

        const std::vector<char> data = ryml::emitrs_yaml<std::vector<char>>(tree);
        if (data.empty())
        {
            APP_WARNING("Could not YAML serialize scene [{0}]", serializeInfo.metadata.name);
            return std::nullopt;
        }

        constexpr size blobMemorySize = sizeof(AssetHeader);
        Sierra::WriteStream blob(blobMemorySize);
        if (!SerializeHeader(blob))
        {
            APP_WARNING("Could not YAML serialize scene [{0}], as writing its asset header failed", serializeInfo.metadata.name);
            return std::nullopt;
        }

        SerializedScene scene
        {
            .data = { reinterpret_cast<const u8*>(data.data()), reinterpret_cast<const u8*>(data.data()) + data.size() },
            .blob = blob.Release()
        };

        return scene;
    }

}
