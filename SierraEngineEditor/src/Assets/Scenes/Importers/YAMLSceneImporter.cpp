//
// Created by Nikolay Kanchevski on 30.11.26.
//

#include "YAMLSceneImporter.h"

#include <SierraEngine/src/Scene/Components/Camera.h>
#include <SierraEngine/src/Scene/Components/DirectionalLight.h>
#include <SierraEngine/src/Scene/Components/MeshRenderer.h>
#include <SierraEngine/src/Scene/Components/PointLight.h>
#include <SierraEngine/src/Scene/Components/Transform.h>

#include "../../Formats/YAML.h"

namespace SierraEngine
{

    namespace
    {
        ProjectionType StringToProjectionType(const std::string_view string)
        {
            if (string == "Perspective")    return ProjectionType::Perspective;
            if (string == "Orthographic")   return ProjectionType::Orthographic;

            return ProjectionType::Perspective;
        }

        bool ImportEnabled(const ryml::ConstNodeRef componentNode)
        {
            return YAML::ImportNumeric<bool>(componentNode.find_child("enabled")).value_or(true);
        }

        void ImportTransform(const ryml::ConstNodeRef node, Transform& transform)
        {
            transform.enabled = ImportEnabled(node);
            transform.position = YAML::ImportVector<f32x3>(node.find_child("position")).value_or(f32x3(0.0f));
            transform.rotation = WrapDegrees(YAML::ImportVector<f32x3>(node.find_child("rotation")).value_or(f32x3(0.0f)));
            transform.scale = YAML::ImportVector<f32x3>(node.find_child("scale")).value_or(f32x3(1.0f));
        }

        void ImportCamera(const ryml::ConstNodeRef node, Camera& camera)
        {
            camera.enabled = ImportEnabled(node);
            camera.projectionType = YAML::ImportEnum(node.find_child("projection"), StringToProjectionType).value_or(camera.projectionType);
            camera.nearClip = YAML::ImportNumeric<f32>(node.find_child("nearClip")).value_or(camera.nearClip);
            camera.farClip = YAML::ImportNumeric<f32>(node.find_child("farClip")).value_or(camera.farClip);
            camera.fieldOfView = YAML::ImportNumeric<f32>(node.find_child("fieldOfView")).value_or(camera.fieldOfView);
        }

        void ImportMeshRenderer(const ryml::ConstNodeRef node, MeshRenderer& meshRenderer)
        {
            meshRenderer.enabled = ImportEnabled(node);

            const std::optional<AssetID> material = YAML::ImportNumeric<AssetID>(node.find_child("material"));
            meshRenderer.material = material.has_value() ? std::optional(MaterialID(*material)) : std::nullopt;
        }

        void ImportDirectionalLight(const ryml::ConstNodeRef node, DirectionalLight& directionalLight)
        {
            directionalLight.enabled = ImportEnabled(node);
            directionalLight.color = YAML::ImportVector<f32x3>(node.find_child("color")).value_or(directionalLight.color);
            directionalLight.intensity = YAML::ImportNumeric<f32>(node.find_child("intensity")).value_or(directionalLight.intensity);
        }

        void ImportPointLight(const ryml::ConstNodeRef node, PointLight& pointLight)
        {
            pointLight.enabled = ImportEnabled(node);
            pointLight.color = YAML::ImportVector<f32x3>(node.find_child("color")).value_or(pointLight.color);
            pointLight.intensity = YAML::ImportNumeric<f32>(node.find_child("intensity")).value_or(pointLight.intensity);
            pointLight.radius = YAML::ImportNumeric<f32>(node.find_child("radius")).value_or(pointLight.radius);
        }

        bool ImportEntities(const ryml::ConstNodeRef rootNode, Scene& scene)
        {
            const ryml::ConstNodeRef entitiesNode = rootNode.find_child("entities");
            if (entitiesNode.invalid() || !entitiesNode.is_seq()) return false;

            for (const ryml::ConstNodeRef entityNode : entitiesNode.children())
            {
                const std::optional<EntityID::ValueType> savedID = YAML::ImportNumeric<EntityID::ValueType>(entityNode.find_child("ID"));
                if (!savedID.has_value())
                {
                    APP_WARNING("Skipped an entity while importing scene [{0}], as its ID is corrupted", scene.GetName());
                    continue;
                }

                const EntityID entityID = EntityID(*savedID);
                if (!scene.CreateEntity(entityID, YAML::ImportString(entityNode.find_child("tag")).value_or("Entity")))
                {
                    APP_WARNING("Skipped entity [{0}] while importing scene [{1}], as its ID is already taken", entityID.GetValue(), scene.GetName());
                    continue;
                }

                if (const std::optional<EntityID::ValueType> parentID = YAML::ImportNumeric<EntityID::ValueType>(entityNode.find_child("parent")); parentID.has_value())
                {
                    scene.SetEntityParent(entityID, EntityID(*parentID));
                }

                if (const ryml::ConstNodeRef node = entityNode.find_child("transform"); !node.invalid()) ImportTransform(node, *scene.GetComponent<Transform>(entityID));
                if (const ryml::ConstNodeRef node = entityNode.find_child("camera"); !node.invalid()) ImportCamera(node, scene.AddEntityComponent<Camera>(entityID));
                if (const ryml::ConstNodeRef node = entityNode.find_child("meshRenderer"); !node.invalid())
                {
                    // Mesh renderers without a mesh have nothing to draw, so they are left out
                    const std::optional<AssetID> mesh = YAML::ImportNumeric<AssetID>(node.find_child("mesh"));
                    if (mesh.has_value()) ImportMeshRenderer(node, scene.AddEntityComponent<MeshRenderer>(entityID, MeshRenderer { .mesh = MeshID(*mesh) }));
                    else APP_WARNING("Skipped mesh renderer of entity [{0}] while importing scene [{1}], as it has no valid mesh", entityID.GetValue(), scene.GetName());
                }
                if (const ryml::ConstNodeRef node = entityNode.find_child("directionalLight"); !node.invalid()) ImportDirectionalLight(node, scene.AddEntityComponent<DirectionalLight>(entityID));
                if (const ryml::ConstNodeRef node = entityNode.find_child("pointLight"); !node.invalid()) ImportPointLight(node, scene.AddEntityComponent<PointLight>(entityID));
            }

            return true;
        }
    }

    /* --- CONSTRUCTORS --- */

    YAMLSceneImporter::YAMLSceneImporter(const SerializedAssetData& data)
        : tree(ryml::parse_in_arena(ryml::to_csubstr(std::string_view(reinterpret_cast<const char*>(data.data()), data.size())))), rootNode(tree.rootref())
    {

    }

    /* --- POLLING METHODS --- */

    std::optional<SceneID> YAMLSceneImporter::ImportID() const
    {
        const std::optional<AssetID> ID = YAMLImporter::ImportID(rootNode);
        if (!ID.has_value()) return std::nullopt;

        return SceneID(*ID);
    }

    std::optional<AssetMetadata> YAMLSceneImporter::ImportMetadata() const
    {
        return YAMLImporter::ImportMetadata(rootNode);
    }

    std::optional<ImportedScene> YAMLSceneImporter::Import(Sierra::Stream& blob) const
    {
        AssetHeader header = { };
        if (blob.ReadAs<AssetHeader>(header) != Sierra::StreamResult::Success)
        {
            APP_WARNING("Cannot YAML import scene, as its header could not be read");
            return std::nullopt;
        }

        if (header.signature.type != TYPE_SIGNATURE)
        {
            APP_WARNING("Cannot YAML import scene, as it is in fact not a texture");
            return std::nullopt;
        }

        if (header.signature.format != FORMAT_SIGNATURE)
        {
            APP_WARNING("Cannot YAML import scene, as it was not serialized with YAML");
            return std::nullopt;
        }

        if (header.version > GetVersion())
        {
            APP_WARNING("Cannot YAML import scene, as it was serialized with a newer version of YAML");
            return std::nullopt;
        }

        const std::optional<SceneID> ID = ImportID();
        if (!ID.has_value())
        {
            APP_WARNING("Cannot YAML import scene, as its ID is corrupted");
            return std::nullopt;
        }

        std::optional<AssetMetadata> metadata = ImportMetadata();
        if (!metadata.has_value())
        {
            APP_WARNING("Cannot YAML import scene, as its metadata is corrupted");
            return std::nullopt;
        }

        Scene scene({ .name = !metadata->name.empty() ? metadata->name : "Scene" });
        if (!ImportEntities(rootNode, scene))
        {
            APP_WARNING("Cannot YAML import scene [{0}], as its entities are corrupted", metadata->name);
            return std::nullopt;
        }

        ImportedScene importedScene
        {
            .ID = SceneID(ID->GetValue()),
            .header = header,
            .metadata = std::move(*metadata),
            .scene = std::move(scene)
        };

        return importedScene;
    }

}
