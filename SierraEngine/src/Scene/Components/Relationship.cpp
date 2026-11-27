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
        const EntityID oldParent = parent;

        parent = 0;
        return oldParent != parent;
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