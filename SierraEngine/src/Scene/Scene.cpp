//
// Created by Nikolay Kanchevski on 22.04.24.
//

#include "Scene.h"

#include "Components/Tag.h"
#include "Components/Transform.h"
#include "Components/Relationship.h"
#include "Components/WorldTransform.h"

#include "SceneResources.h"

namespace SierraEngine
{

    namespace
    {
        void AddRequiredComponents(Scene& scene, const EntityID entityID, const std::string_view tag)
        {
            scene.AddEntityComponent<Tag>(entityID, tag);
            scene.AddEntityComponent<Relationship>(entityID);
            scene.AddEntityComponent<Transform>(entityID);
            scene.AddEntityComponent<WorldTransform>(entityID);
        }

        void UpdateWorldTransform(Scene& scene, const EntityID entityID, const Matrix4x4& parentWorldMatrix)
        {
            const Matrix4x4 worldMatrix = parentWorldMatrix * scene.GetEntityComponent<Transform>(entityID)->GetTransformationMatrix();
            scene.GetEntityComponent<WorldTransform>(entityID)->SetMatrix(worldMatrix);

            for (const EntityID childID : scene.GetEntityChildren(entityID))
            {
                UpdateWorldTransform(scene, childID, worldMatrix);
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


    bool Scene::DestroyEntity(const EntityID entityID)
    {
        if (!EntityExists(entityID))
        {
            APP_WARNING("Cannot destroy invalid entity [{0}]", entityID.GetValue());
            return false;
        }

        RemoveEntityParent(entityID);
        for (const EntityID childID : GetEntityChildren(entityID))
        {
            RemoveEntityChild(entityID, childID);
        }

        registry.destroy(static_cast<entt::entity>(entityID.GetValue()));
        return true;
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
            APP_WARNING("Cannot assign invalid entity [{0}] as parent of entity [{1}]", parentID.GetValue(), GetEntityComponent<Tag>(entityID)->GetName());
            return false;
        }

        Relationship* relationship = GetEntityComponent<Relationship>(entityID);
        Relationship* newParentRelationship = GetEntityComponent<Relationship>(parentID);

        if (const EntityID currentParentID = relationship->GetParentID(); currentParentID != 0)
        {
            Relationship* const currentParentRelationship = GetEntityComponent<Relationship>(currentParentID);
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

        Relationship* const relationship = GetEntityComponent<Relationship>(entityID);
        Relationship* const parentRelationship = GetEntityComponent<Relationship>(relationship->GetParentID());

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
            APP_WARNING("Cannot add invalid child [{0}] to entity [{1}]", childID.GetValue(), GetEntityComponent<Tag>(childID)->GetName());
            return false;
        }

        Relationship* relationship = GetEntityComponent<Relationship>(entityID);
        Relationship* childRelationship = GetEntityComponent<Relationship>(childID);

        if (const EntityID currentParentID = childRelationship->GetParentID(); currentParentID != 0)
        {
            Relationship* const currentParentRelationship = GetEntityComponent<Relationship>(currentParentID);
            currentParentRelationship->RemoveChild(childID);
        }
        else
        {
            const auto iterator = std::ranges::find(rootEntities, childID);
            if (iterator != rootEntities.end()) rootEntities.erase(iterator);
        }

        relationship->AddChild(childID);
        childRelationship->SetParent(entityID);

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
            APP_WARNING("Cannot remove invalid child [{0}] from entity [{1}]", childID.GetValue(), GetEntityComponent<Tag>(entityID)->GetTag());
            return false;
        }

        Relationship* const relationship = GetEntityComponent<Relationship>(entityID);
        Relationship* const childRelationship = GetEntityComponent<Relationship>(childID);

        relationship->RemoveChild(childID);
        childRelationship->RemoveParent();

        rootEntities.push_back(childID);
        return true;
    }

    /* --- GETTER METHODS --- */

    bool Scene::EntityExists(const EntityID entityID) const noexcept
    {
        return GetEntityComponent<Relationship>(entityID) != nullptr;
    }

    bool Scene::EntityHasParent(const EntityID entityID) const noexcept
    {
        if (!EntityExists(entityID))
        {
            APP_WARNING("Cannot check parent of invalid entity [{0}]", entityID.GetValue());
            return false;
        }

        return GetEntityComponent<Relationship>(entityID)->GetParentID() != 0;
    }

    EntityID Scene::GetEntityParent(const EntityID entityID) const noexcept
    {
        if (!EntityExists(entityID))
        {
            APP_WARNING("Cannot get parent of invalid entity [{0}]", entityID.GetValue());
            return EntityID(0);
        }

        return GetEntityComponent<Relationship>(entityID)->GetParentID();
    }

    std::span<const EntityID> Scene::GetEntityChildren(const EntityID entityID) const noexcept
    {
        if (!EntityExists(entityID))
        {
            APP_WARNING("Cannot get children of invalid entity [{0}]", entityID.GetValue());
            return { };
        }

        return GetEntityComponent<Relationship>(entityID)->GetChildrenIDs();
    }

}
