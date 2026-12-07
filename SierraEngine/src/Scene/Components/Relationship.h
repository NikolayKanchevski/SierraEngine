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
        Relationship() noexcept = default;

        /* --- SETTER METHODS --- */
        void SetParent(EntityID parent) noexcept;
        bool RemoveParent() noexcept;

        void AddChild(EntityID child) noexcept;
        bool RemoveChild(EntityID child) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool HasParent() const noexcept { return parent.has_value(); }
        [[nodiscard]] std::optional<EntityID> GetParent() const noexcept { return parent; }
        [[nodiscard]] std::span<const EntityID> GetChildren() const noexcept { return children; }

        /* --- TYPE DATA --- */
        [[nodiscard]] constexpr static std::string_view GetName() { return "Relationship"; }

        /* --- COPY SEMANTICS --- */
        Relationship(const Relationship&) = delete;
        Relationship& operator=(const Relationship&) = delete;

        /* --- MOVE SEMANTICS --- */
        Relationship(Relationship&&) noexcept = default;
        Relationship& operator=(Relationship&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~Relationship() noexcept = default;
    
    private:
        std::optional<EntityID> parent = { };
        std::vector<EntityID> children = { };

    };

}
