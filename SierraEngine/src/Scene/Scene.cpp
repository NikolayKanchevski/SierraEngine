//
// Created by Nikolay Kanchevski on 22.04.24.
//

#include "Scene.h"

#include "Components/Tag.h"
#include "Components/Transform.h"
#include "Components/MeshRenderer.h"
#include "Components/Relationship.h"
#include "Components/WorldTransform.h"

namespace SierraEngine
{

    namespace
    {
        void AddRequiredComponents(Scene& scene, const EntityID entity, const std::string_view tag)
        {
            scene.AddEntityComponent<Tag>(entity, tag);
            scene.AddEntityComponent<Relationship>(entity);
            scene.AddEntityComponent<Transform>(entity);
            scene.AddEntityComponent<WorldTransform>(entity);
        }

        void UpdateWorldTransform(Scene& scene, const EntityID entityID, const Matrix4x4& parentWorldMatrix)
        {
            const Matrix4x4 worldMatrix = parentWorldMatrix * scene.GetComponent<Transform>(entityID)->GetTransformationMatrix();
            scene.GetComponent<WorldTransform>(entityID)->SetMatrix(worldMatrix);

            const Relationship& relationship = *scene.GetComponent<const Relationship>(entityID);
            for (const EntityID child : relationship.GetChildren())
            {
                UpdateWorldTransform(scene, child, worldMatrix);
            }
        }
    }

    /* --- CONSTRUCTORS --- */

    Scene::Scene(const SceneCreateInfo& createInfo)
        : name(createInfo.name)
    {
        APP_THROW_IF(createInfo.name.empty(), Sierra::InvalidValueError("Cannot create scene, as specified name must not be empty"));
    }

    /* --- POLLING METHODS --- */

    void Scene::Update()
    {
        for (const EntityID rootEntityID : rootEntities)
        {
            UpdateWorldTransform(*this, rootEntityID, Matrix4x4(1.0f));
        }
    }

    EntityID Scene::CreateEntity(const std::string_view tag)
    {
        const EntityID entityID = EntityID(static_cast<EntityID::ValueType>(registry.create()));
        AddRequiredComponents(*this, entityID, tag);

        rootEntities.push_back(entityID);
        return entityID;
    }

    bool Scene::CreateEntity(const EntityID ID, const std::string_view tag)
    {
        if (EntityExists(ID))
            return false;

        const entt::entity entity = static_cast<entt::entity>(ID.GetValue());
        if (registry.create(entity) != entity)
            return false;

        AddRequiredComponents(*this, ID, tag);

        rootEntities.push_back(ID);
        return true;
    }


    bool Scene::DestroyEntity(const EntityID entity)
    {
        if (!EntityExists(entity))
        {
            APP_WARNING("Cannot destroy invalid entity [{0}]", entity.GetValue());
            return false;
        }

        RemoveEntityParent(entity);

        const Relationship& relationship = *GetComponent<const Relationship>(entity);
        for (const EntityID childID : relationship.GetChildren())
        {
            RemoveEntityChild(entity, childID);
        }

        registry.destroy(static_cast<entt::entity>(entity.GetValue()));
        return true;
    }

    std::optional<EntityID> Scene::SpawnModel(AssetManager& assetManager, const ModelID modelID)
    {
        const ModelAsset* model = assetManager.GetModel(modelID);
        if (model == nullptr)
        {
            APP_WARNING("Cannot spawn model, as it has not been imported");
            return std::nullopt;
        }

        const std::span<const ModelNode> rootNodes = model->GetNodes();
        if (rootNodes.empty())
        {
            APP_WARNING("Cannot spawn model, as it has no nodes");
            return std::nullopt;
        }

        const std::span<const ModelMeshReference> meshes = model->GetMeshes();
        const std::function<EntityID(const ModelNode&)> SpawnNode = [this, meshes, &SpawnNode](const ModelNode& node) -> EntityID
        {
            const EntityID entityID = CreateEntity(node.name);

            // Entities hold a single mesh renderer, so nodes with more meshes get a child entity for each
            for (const uint32 meshIndex : node.meshIndices)
            {
                if (meshIndex >= meshes.size())
                {
                    APP_WARNING("Skipped mesh [{0}] of model node [{1}], as model only has [{2}] meshes", meshIndex, node.name, meshes.size());
                    continue;
                }

                const ModelMeshReference& mesh = meshes[meshIndex];
                EntityID meshEntityID = entityID;
                if (node.meshIndices.size() > 1)
                {
                    meshEntityID = CreateEntity(SR_FORMAT("{0}_{1}", node.name, meshIndex));
                    AddEntityChild(entityID, meshEntityID);
                }

                MeshRenderer& meshRenderer = AddEntityComponent<MeshRenderer>(meshEntityID, mesh.mesh);
                meshRenderer.SetMaterial(mesh.material);
            }

            for (const ModelNode& child : node.children)
            {
                AddEntityChild(entityID, SpawnNode(child));
            }

            return entityID;
        };

        if (rootNodes.size() == 1) return SpawnNode(rootNodes[0]);

        // Group root nodes under one entity, so model can be moved as a whole
        const EntityID rootEntityID = CreateEntity("Model");
        for (const ModelNode& rootNode : rootNodes)
        {
            AddEntityChild(rootEntityID, SpawnNode(rootNode));
        }

        return rootEntityID;
    }

    /* --- SETTER METHODS --- */

    bool Scene::SetEntityParent(const EntityID entityID, const EntityID parentID) noexcept
    {
        if (!EntityExists(entityID))
        {
            APP_WARNING("Cannot set parent of invalid entity [{0}]", entityID.GetValue());
            return false;
        }

        if (!EntityExists(parentID))
        {
            APP_WARNING("Cannot assign invalid entity [{0}] as parent of entity [{1}]", parentID.GetValue(), GetComponent<Tag>(entityID)->GetName());
            return false;
        }

        Relationship* relationship = GetComponent<Relationship>(entityID);
        Relationship* newParentRelationship = GetComponent<Relationship>(parentID);

        if (relationship->HasParent())
        {
            Relationship* const currentParentRelationship = GetComponent<Relationship>(*relationship->GetParent());
            currentParentRelationship->RemoveChild(entityID);
        }

        relationship->SetParent(parentID);
        newParentRelationship->AddChild(entityID);

        const auto iterator = std::ranges::find(rootEntities, entityID);
        if (iterator != rootEntities.end()) rootEntities.erase(iterator);

        return true;
    }

    bool Scene::RemoveEntityParent(const EntityID entityID) noexcept
    {
        if (!EntityExists(entityID))
        {
            APP_WARNING("Cannot remove parent of invalid entity [{0}]", entityID.GetValue());
            return false;
        }

        Relationship* const relationship = GetComponent<Relationship>(entityID);
        if (!relationship->HasParent()) return false;

        Relationship* const parentRelationship = GetComponent<Relationship>(*relationship->GetParent());

        relationship->RemoveParent();
        parentRelationship->RemoveChild(entityID);

        rootEntities.push_back(entityID);
        return true;
    }

    bool Scene::AddEntityChild(const EntityID entityID, const EntityID childID) noexcept
    {
        if (!EntityExists(entityID))
        {
            APP_WARNING("Cannot add child to invalid entity [{0}]", entityID.GetValue());
            return false;
        }

        if (!EntityExists(childID))
        {
            APP_WARNING("Cannot add invalid child [{0}] to entity [{1}]", childID.GetValue(), GetComponent<Tag>(childID)->GetName());
            return false;
        }

        Relationship& relationship = *GetComponent<Relationship>(entityID);
        Relationship& childRelationship = *GetComponent<Relationship>(childID);

        if (childRelationship.HasParent())
        {
            Relationship* const parentRelationship = GetComponent<Relationship>(*childRelationship.GetParent());
            parentRelationship->RemoveChild(childID);
        }
        else
        {
            const auto iterator = std::ranges::find(rootEntities, childID);
            if (iterator != rootEntities.end()) rootEntities.erase(iterator);
        }

        relationship.AddChild(childID);
        childRelationship.SetParent(entityID);

        return true;
    }

    bool Scene::RemoveEntityChild(const EntityID entityID, const EntityID childID) noexcept
    {
        if (!EntityExists(entityID))
        {
            APP_WARNING("Cannot remove child of invalid entity [{0}]", entityID.GetValue());
            return false;
        }

        if (!EntityExists(childID))
        {
            APP_WARNING("Cannot remove invalid child [{0}] from entity [{1}]", childID.GetValue(), GetComponent<Tag>(entityID)->GetTag());
            return false;
        }

        Relationship* const relationship = GetComponent<Relationship>(entityID);
        Relationship* const childRelationship = GetComponent<Relationship>(childID);

        relationship->RemoveChild(childID);
        childRelationship->RemoveParent();

        rootEntities.push_back(childID);
        return true;
    }

    /* --- GETTER METHODS --- */

    bool Scene::EntityExists(const EntityID entityID) const noexcept
    {
        return GetComponent<Relationship>(entityID) != nullptr;
    }

}
