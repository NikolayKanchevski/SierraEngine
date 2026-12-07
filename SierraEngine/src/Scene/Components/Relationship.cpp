//
// Created by Nikolay Kanchevski on 15.05.24.
//

#include "Relationship.h"

namespace SierraEngine
{

    /* --- SETTER METHODS --- */

    void Relationship::SetParent(const EntityID givenParent) noexcept
    {
        parent = givenParent;
    }

    bool Relationship::RemoveParent() noexcept
    {
        const bool hadParent = parent.has_value();

        parent = std::nullopt;
        return hadParent;
    }

    void Relationship::AddChild(const EntityID child) noexcept
    {
        children.push_back(child);
    }

    bool Relationship::RemoveChild(const EntityID child) noexcept
    {
        const auto iterator = std::ranges::find(children, child);
        if (iterator != children.end())
        {
            children.erase(iterator);
            return true;
        }

        return false;
    }

}