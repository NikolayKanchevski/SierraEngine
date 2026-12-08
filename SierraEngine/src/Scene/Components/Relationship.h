//
// Created by Nikolay Kanchevski on 15.05.24.
//

#pragma once

#include "../Component.h"

#include "../EntityID.h"

namespace SierraEngine
{

    class SIERRA_ENGINE_API Relationship final : public Component
    {
    public:
        /* --- CONSTRUCTORS --- */
        Relationship() = default;

        /* --- SETTER METHODS --- */
        void SetParent(EntityID parent);
        bool RemoveParent();

        void AddChild(EntityID child);
        bool RemoveChild(EntityID child);

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool HasParent() const { return parent.has_value(); }
        [[nodiscard]] std::optional<EntityID> GetParent() const { return parent; }
        [[nodiscard]] std::span<const EntityID> GetChildren() const { return children; }

        /* --- TYPE DATA --- */
        [[nodiscard]] constexpr static std::string_view GetName() { return "Relationship"; }

    private:
        std::optional<EntityID> parent = { };
        std::vector<EntityID> children = { };

    };

}
