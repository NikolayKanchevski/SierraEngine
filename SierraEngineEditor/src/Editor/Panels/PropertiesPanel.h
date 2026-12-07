//
// Created by Nikolay Kanchevski on 28.10.24.
//

#pragma once

#include <SierraEngine/src/Scene/Scene.h>

#include "../../Assets/EditorAssetManager.h"

namespace SierraEngine
{

    struct PropertiesPanelDrawInfo
    {
        Scene& scene;
        EditorAssetManager& assetManager;
        std::optional<EntityID> selectedEntity = std::nullopt;
    };

    namespace PropertiesPanel
    {
        void Draw(const PropertiesPanelDrawInfo& drawInfo);
    }

}