//
// Created by Nikolay Kanchevski on 30.11.26.
//

#pragma once

#include <SierraEngine/src/Scene/Scene.h>

#include "../AssetSerializeWizard.h"

namespace SierraEngine
{

    struct SceneSerializeWizardCreateInfo
    {
        const Sierra::PlatformContext& platformContext;
        const Sierra::Path* outputDirectoryPath = nullptr;
        const Scene& scene;
    };

    class SceneSerializeWizard final : public AssetSerializeWizard
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit SceneSerializeWizard(const SceneSerializeWizardCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        [[nodiscard]] bool Draw(const ApplicationFrame& applicationFrame, const CommandFrame& commandFrame) override;

        /* --- CONSTANTS --- */
        constexpr static std::string_view OUTPUT_FILE_EXTENSION = ".scene";

    private:
        enum class SceneSerializeFormat : u8
        {
            YAML
        };

        u32 sceneFormatIndex = 0;
        const Scene* scene = nullptr;
        AssetMetadata metadata = { };

        bool Serialize(const ApplicationFrame& applicationFrame);

    };

}
