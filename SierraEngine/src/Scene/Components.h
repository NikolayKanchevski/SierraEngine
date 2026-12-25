//
// Created by Nikolay Kanchevski on 28.10.24.
//

#pragma once

#include "Components/Tag.h"
#include "Components/Camera.h"
#include "Components/Transform.h"
#include "Components/PointLight.h"
#include "Components/Relationship.h"
#include "Components/MeshRenderer.h"
#include "Components/ShapeRenderer.h"
#include "Components/WorldTransform.h"
#include "Components/DirectionalLight.h"

namespace SierraEngine
{

    template<typename... Components>
    struct ComponentGroup
    {
        // Ignore const, so read-only views and lookups match too
        template<typename T>
        constexpr static bool Contains = (std::is_same_v<std::remove_cv_t<T>, Components> || ...);
    };

    using AllComponents = ComponentGroup<Tag, Relationship, Transform, WorldTransform, Camera, MeshRenderer, ShapeRenderer, DirectionalLight, PointLight>;
    template<typename T> concept ComponentType = AllComponents::Contains<T>;

}
