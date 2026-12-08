//
// Created by Nikolay Kanchevski on 15.05.24.
//

#pragma once

#include <SierraEngine/src/Scene/Scene.h>

namespace SierraEngine
{

    class HierarchyPanel final
    {
    public:
        /* --- CONSTRUCTORS --- */
        HierarchyPanel() = default;

        /* --- POLLING METHODS --- */
        void Draw(const Scene& scene);

        /* --- SETTER METHODS --- */
        void SelectEntity(EntityID entity, bool additive);
        void ClearSelection();

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::optional<EntityID> GeSelectedEntity() const { return !selectedEntities.empty() ? std::optional(selectedEntities.front()) : std::nullopt; }
        [[nodiscard]] std::span<const EntityID> GetSelectedEntities() const { return selectedEntities; }

    private:
        std::vector<EntityID> selectedEntities = { };
        std::optional<EntityID> revealedEntity = std::nullopt; // Selected from outside the panel, so it is scrolled to, with its parents opened

        void DrawEntity(const Scene& scene, EntityID entity);

    };

}
