//
// Created by Nikolay Kanchevski on 28.10.24.
//

#pragma once

#include "Components/Camera.h"
#include "Components/DirectionalLight.h"
#include "Components/Tag.h"
#include "Components/Transform.h"
#include "Components/MeshRenderer.h"
#include "Components/PointLight.h"

namespace SierraEngine
{

    template<ComponentType... Components>
    struct ComponentGroup
    {
        template<ComponentType Component>
        constexpr static bool Contains = (std::is_same_v<Component, Components> || ...);
    };

    using AllComponents = ComponentGroup<Tag, Transform, Camera, MeshRenderer, DirectionalLight, PointLight>;
    using RequiredComponents = ComponentGroup<Tag, Transform>;

}