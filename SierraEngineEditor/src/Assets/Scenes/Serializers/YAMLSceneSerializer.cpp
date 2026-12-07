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
                default:                                break;
            }

            return "Undefined";
        }

        // Unlike YAML::SerializeNumeric(), floats are written in full, so that transforms come back exactly as they were
        void SerializeFloat(ryml::NodeRef node, const float32 value)
        {
            node.save(SR_FORMAT("{0}", value));
            node.set_val_style(ryml::VAL_PLAIN);
        }

        void SerializeFloatVector(ryml::NodeRef node, const Vector3 value)
        {
            node.set_seq();
            node.set_container_style(ryml::FLOW_SL | ryml::FLOW_SPC);

            for (size i = 0; i < Vector3::length(); i++)
            {
                ryml::NodeRef child = node.append_child();
                child.save(SR_FORMAT("{0}", value[i]));
                child.set_val_style(ryml::VAL_PLAIN);
            }
        }

        ryml::NodeRef SerializeComponent(ryml::NodeRef entityNode, const ryml::csubstr key, const Component& component)
        {
            ryml::NodeRef componentNode = entityNode[key];
            componentNode.set_map();

            YAML::SerializeNumeric(componentNode["enabled"], component.IsEnabled());
            return componentNode;
        }

        void SerializeEntity(ryml::NodeRef entitiesNode, const Scene& scene, const EntityID entity, const std::optional<EntityID> parentID)
        {
            ryml::NodeRef entityNode = entitiesNode.append_child();
            entityNode.set_map();

            YAML::SerializeNumeric(entityNode["ID"], entity.GetValue());
            if (parentID.has_value()) YAML::SerializeNumeric(entityNode["parent"], parentID->GetValue());

            YAML::SerializeString(entityNode["tag"], scene.GetComponent<Tag>(entity)->GetTag());
            entityNode["tag"].set_val_style(ryml::VAL_DQUO);

            if (const Transform* transform = scene.GetComponent<Transform>(entity); transform != nullptr)
            {
                ryml::NodeRef node = SerializeComponent(entityNode, "transform", *transform);
                SerializeFloatVector(node["position"], transform->GetPosition());
                SerializeFloatVector(node["rotation"], transform->GetRotation());
                SerializeFloatVector(node["scale"], transform->GetScale());
            }

            if (const Camera* camera = scene.GetComponent<Camera>(entity); camera != nullptr)
            {
                ryml::NodeRef node = SerializeComponent(entityNode, "camera", *camera);
                YAML::SerializeEnum(node["projection"], camera->GetProjectionType(), ProjectionTypeToString);
                SerializeFloat(node["nearClip"], camera->GetNearClip());
                SerializeFloat(node["farClip"], camera->GetFarClip());
                SerializeFloat(node["fieldOfView"], camera->GetFieldOfView());
            }

            if (const MeshRenderer* meshRenderer = scene.GetComponent<MeshRenderer>(entity); meshRenderer != nullptr)
            {
                ryml::NodeRef node = SerializeComponent(entityNode, "meshRenderer", *meshRenderer);

                YAML::SerializeNumeric(node["mesh"], meshRenderer->GetMesh().GetValue());

                // Meshes without a material leave it out, so default material is used for them
                if (const std::optional<MaterialID> material = meshRenderer->GetMaterial(); material.has_value()) YAML::SerializeNumeric(node["material"], material->GetValue());
            }

            if (const DirectionalLight* directionalLight = scene.GetComponent<DirectionalLight>(entity); directionalLight != nullptr)
            {
                ryml::NodeRef node = SerializeComponent(entityNode, "directionalLight", *directionalLight);
                SerializeFloatVector(node["color"], directionalLight->GetColor());
                SerializeFloat(node["intensity"], directionalLight->GetIntensity());
            }

            if (const PointLight* pointLight = scene.GetComponent<PointLight>(entity); pointLight != nullptr)
            {
                ryml::NodeRef node = SerializeComponent(entityNode, "pointLight", *pointLight);
                SerializeFloatVector(node["color"], pointLight->GetColor());
                SerializeFloat(node["intensity"], pointLight->GetIntensity());
                SerializeFloat(node["radius"], pointLight->GetRadius());
            }

            // Parents come before their children, so importing them in order can parent every entity as it is created
            const Relationship& relationship = *scene.GetComponent<const Relationship>(entity);
            for (const EntityID child : relationship.GetChildren())
            {
                SerializeEntity(entitiesNode, scene, child, entity);
            }
        }
    }

    /* --- POLLING METHODS --- */

    std::optional<SerializedScene> YAMLSceneSerializer::Serialize(const SceneSerializeInfo& serializeInfo, SceneID& outID) const
    {
        ryml::Tree tree = { };
        outID = SceneID(Sierra::RNG().Random<SceneID::ValueType>());

        ryml::NodeRef rootNode = tree.rootref();
        rootNode.set_map();

        SerializeID(rootNode, outID.GetValue());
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
        if (const Sierra::StreamResult result = SerializeHeader(blob); result != Sierra::StreamResult::Success)
        {
            APP_WARNING("Could not YAML serialize scene [{0}], as writing its asset header failed", serializeInfo.metadata.name);
            return std::nullopt;
        }

        SerializedScene scene
        {
            .data = { reinterpret_cast<const uint8*>(data.data()), reinterpret_cast<const uint8*>(data.data()) + data.size() },
            .blob = blob.Release()
        };

        return scene;
    }

}
