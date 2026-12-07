//
// Created by Nikolay Kanchevski on 15.05.24.
//

#include "HierarchyPanel.h"

#include <SierraEngine/src/Scene/Components/Relationship.h>
#include <SierraEngine/src/Scene/Components/Tag.h>

namespace SierraEngine
{

    namespace
    {
        [[nodiscard]] bool IsAncestor(const Scene& scene, const EntityID entity, EntityID descendant)
        {
            while (const std::optional<EntityID> parent = scene.GetComponent<const Relationship>(descendant)->GetParent())
            {
                if (*parent == entity) return true;
                descendant = *parent;
            }
            return false;
        }
    }

    /* --- POLLING METHODS --- */

    void HierarchyPanel::Draw(const Scene& scene)
    {
        std::erase_if(selectedEntities, [&scene](const EntityID entityID) -> bool { return !scene.EntityExists(entityID); });
        if (revealedEntity.has_value() && !scene.EntityExists(*revealedEntity)) revealedEntity = std::nullopt;

        if (ImGui::Begin("Hierarchy", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_NoNav))
        {
            ImGui::Separator();

            for (const EntityID entityID : scene.GetRootEntities())
            {
                DrawEntity(scene, entityID);
                ImGui::Separator();
            }

            revealedEntity = std::nullopt;
        }
        ImGui::End();
    }

    /* --- SETTER METHODS --- */

    void HierarchyPanel::SelectEntity(const EntityID entity, const bool additive)
    {
        // Toggle entity within selection when additive, otherwise make it the only selected one
        if (additive)
        {
            if (const auto iterator = std::ranges::find(selectedEntities, entity); iterator != selectedEntities.end())
            {
                selectedEntities.erase(iterator);
                return;
            }
            selectedEntities.emplace_back(entity);
        }
        else
        {
            selectedEntities = { entity };
        }

        revealedEntity = entity;
    }

    void HierarchyPanel::ClearSelection() noexcept
    {
        selectedEntities.clear();
        revealedEntity = std::nullopt;
    }

    /* --- PRIVATE METHODS --- */

    void HierarchyPanel::DrawEntity(const Scene& scene, EntityID entity)
    {
        const auto iterator = std::ranges::find(selectedEntities, entity);
        const bool selected = iterator != selectedEntities.end();

        // Open parents of entity to reveal, so it is drawn
        if (revealedEntity.has_value() && IsAncestor(scene, entity, *revealedEntity)) ImGui::SetNextItemOpen(true);

        const std::span<const EntityID> children = scene.GetComponent<const Relationship>(entity)->GetChildren();
        const bool opened = ImGui::TreeNodeEx(std::to_string(entity.GetValue()).data(), ImGuiTreeNodeFlags_DrawLinesToNodes | ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_FramePadding | ImGuiTreeNodeFlags_SpanAvailWidth | (selected * ImGuiTreeNodeFlags_Selected) | (children.empty() * ImGuiTreeNodeFlags_Leaf), "%s", scene.GetComponent<Tag>(entity)->GetTag().data());
        if (revealedEntity == entity) ImGui::SetScrollHereY();

        if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
        {
            if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl) || ImGui::IsKeyDown(ImGuiKey_LeftSuper))
            {
                if (!selected) selectedEntities.emplace_back(entity);
                else selectedEntities.erase(iterator);
            }
            else
            {
                selectedEntities = { entity };
            }
        }

        if (opened)
        {
            for (const EntityID child : children)
            {
                DrawEntity(scene, child);
            }

            ImGui::TreePop();
        }
    }


}
