//
// Created by Nikolay Kanchevski on 22.04.24.
//

#pragma once

#include "EntityID.h"
#include "Components.h"
#include "../Assets/AssetManager.h"

namespace SierraEngine
{

    struct SceneCreateInfo
    {
        std::string_view name = "Scene";
    };

    class SIERRA_ENGINE_API Scene final
    {
    public:
        /* --- TYPE DEFINITIONS --- */
        template<ComponentType... Components>
        using ComponentCallback = std::function<bool(Components&...)>;

        template<ComponentType... Components>
        using EntityComponentCallback = std::function<bool(EntityID, Components&...)>;

        /* --- CONSTRUCTORS --- */
        Scene() = default;
        explicit Scene(const SceneCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Update();

        [[nodiscard]] EntityID CreateEntity(std::string_view tag = "Entity");
        [[nodiscard]] bool CreateEntity(EntityID ID, std::string_view tag = "Entity");
        bool DestroyEntity(EntityID entity);

        [[nodiscard]] std::optional<EntityID> SpawnModel(AssetManager& assetManager, ModelID modelID);

        template<ComponentType Component, typename... Args>
        Component& AddEntityComponent(const EntityID entityID, Args&&... args)
        {
            return registry.get_or_emplace<Component>(static_cast<entt::entity>(entityID.GetValue()), std::forward<Args>(args)...);
        }

        template<ComponentType Component>
        bool RemoveEntityComponent(const EntityID entityID)
        {
            return registry.remove<Component>(static_cast<entt::entity>(entityID.GetValue())) > 0;
        }

        template<ComponentType... Components>
        void ForEachComponent(const ComponentCallback<const Components...>& Callback) const
        {
            ForEachComponentInView(registry.view<const Components...>(), Callback);
        }

        template<ComponentType... Components>
        void ForEachEntityComponent(const EntityComponentCallback<const Components...>& Callback) const
        {
            ForEachEntityComponentInView(registry.view<const Components...>(), Callback);
        }

        /* --- SETTER METHODS --- */
        bool SetEntityParent(EntityID entityID, EntityID parentID);
        bool RemoveEntityParent(EntityID entityID);

        bool AddEntityChild(EntityID entityID, EntityID childID);
        bool RemoveEntityChild(EntityID entityID, EntityID childID);

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string_view GetName() const { return name; }

        [[nodiscard]] bool EntityExists(EntityID entityID) const;
        [[nodiscard]] u32 GetEntityCount() const { return entityCount; }

        template<ComponentType Component>
        [[nodiscard]] bool EntityHasComponent(const EntityID entityID) const
        {
            return registry.any_of<Component>(static_cast<entt::entity>(entityID.GetValue()));
        }

        template<ComponentType Component>
        [[nodiscard]] Component* GetComponent(const EntityID entityID)
        {
            return registry.try_get<Component>(static_cast<entt::entity>(entityID.GetValue()));
        }

        template<ComponentType Component>
        [[nodiscard]] const Component* GetComponent(const EntityID entityID) const
        {
            return registry.try_get<const Component>(static_cast<entt::entity>(entityID.GetValue()));
        }

        [[nodiscard]] std::span<const EntityID> GetRootEntities() const { return rootEntities; }

    private:
        std::string name = { };

        u32 entityCount = 0;
        entt::registry registry = { };

        std::vector<EntityID> rootEntities = { };

        template<typename View, typename CallbackType>
        static void ForEachComponentInView(const View& view, const CallbackType& Callback)
        {
            // Views pass each entity along with its components, which callbacks do not take
            for (const auto element : view.each())
            {
                if (std::apply([&Callback](const entt::entity, auto&... components) -> bool { return Callback(components...); }, element))
                {
                    break;
                }
            }
        }

        template<typename View, typename CallbackType>
        static void ForEachEntityComponentInView(const View& view, const CallbackType& Callback)
        {
            // Views pass each entity along with its components, which callbacks do not take
            for (const auto element : view.each())
            {
                if (std::apply([&Callback](const entt::entity entityID, auto&... components) -> bool { return Callback(EntityID(static_cast<ENTT_ID_TYPE>(entityID)), components...); }, element))
                {
                    break;
                }
            }
        }

    };

}
