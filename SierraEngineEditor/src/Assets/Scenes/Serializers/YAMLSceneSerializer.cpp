//
// Created by Nikolay Kanchevski on 30.11.26.
//

#include "YAMLSceneSerializer.h"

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

        void SerializeEntity(ryml::NodeRef entitiesNode, const Scene& scene, const EntityID entityID, const std::optional<EntityID> parentID)
        {
            ryml::NodeRef entityNode = entitiesNode.append_child();
            entityNode.set_map();

            YAML::SerializeNumeric(entityNode["ID"], entityID.GetValue());
            if (parentID.has_value()) YAML::SerializeNumeric(entityNode["parent"], parentID->GetValue());

            YAML::SerializeString(entityNode["tag"], scene.GetEntityComponent<Tag>(entityID)->GetTag());
            entityNode["tag"].set_val_style(ryml::VAL_DQUO);

            if (const Transform* transform = scene.GetEntityComponent<Transform>(entityID); transform != nullptr)
            {
                ryml::NodeRef node = SerializeComponent(entityNode, "transform", *transform);
                SerializeFloatVector(node["position"], transform->GetPosition());
                SerializeFloatVector(node["rotation"], transform->GetRotation());
                SerializeFloatVector(node["scale"], transform->GetScale());
            }

            if (const Camera* camera = scene.GetEntityComponent<Camera>(entityID); camera != nullptr)
            {
                ryml::NodeRef node = SerializeComponent(entityNode, "camera", *camera);
                YAML::SerializeEnum(node["projection"], camera->GetProjectionType(), ProjectionTypeToString);
                SerializeFloat(node["nearClip"], camera->GetNearClip());
                SerializeFloat(node["farClip"], camera->GetFarClip());
                SerializeFloat(node["fieldOfView"], camera->GetFieldOfView());
            }

            if (const MeshRenderer* meshRenderer = scene.GetEntityComponent<MeshRenderer>(entityID); meshRenderer != nullptr)
            {
                ryml::NodeRef node = SerializeComponent(entityNode, "meshRenderer", *meshRenderer);

                // Meshes are not assets yet, so they are stored as the ranges of the arena they were uploaded to, which only match if the same meshes are uploaded in the same order
                const MeshView& mesh = meshRenderer->GetMesh();
                ryml::NodeRef meshNode = node["mesh"];
                meshNode.set_map();
                YAML::SerializeNumeric(meshNode["vertexOffset"], mesh.vertexOffset);
                YAML::SerializeNumeric(meshNode["vertexCount"], mesh.vertexCount);
                YAML::SerializeNumeric(meshNode["indexOffset"], mesh.indexOffset);
                YAML::SerializeNumeric(meshNode["indexCount"], mesh.indexCount);

                SerializeFloatVector(node["albedoColor"], meshRenderer->GetAlbedoColor());
                SerializeFloat(node["specularStrength"], meshRenderer->GetSpecularStrength());
                SerializeFloat(node["shininess"], meshRenderer->GetShininess());
            }

            if (const DirectionalLight* directionalLight = scene.GetEntityComponent<DirectionalLight>(entityID); directionalLight != nullptr)
            {
                ryml::NodeRef node = SerializeComponent(entityNode, "directionalLight", *directionalLight);
                SerializeFloatVector(node["color"], directionalLight->GetColor());
                SerializeFloat(node["intensity"], directionalLight->GetIntensity());
            }

            if (const PointLight* pointLight = scene.GetEntityComponent<PointLight>(entityID); pointLight != nullptr)
            {
                ryml::NodeRef node = SerializeComponent(entityNode, "pointLight", *pointLight);
                SerializeFloatVector(node["color"], pointLight->GetColor());
                SerializeFloat(node["intensity"], pointLight->GetIntensity());
                SerializeFloat(node["radius"], pointLight->GetRadius());
            }

            // Parents come before their children, so importing them in order can parent every entity as it is created
            for (const EntityID childID : scene.GetEntityChildren(entityID))
            {
                SerializeEntity(entitiesNode, scene, childID, entityID);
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

        SerializeID(rootNode, outID);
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
