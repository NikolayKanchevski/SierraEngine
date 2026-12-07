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
        explicit SceneSerializeWizard(const SceneSerializeWizardCreateInfo& createInfo) noexcept;

        /* --- POLLING METHODS --- */
        [[nodiscard]] bool Draw(const ApplicationFrame& applicationFrame, const CommandFrame& commandFrame) override;

        /* --- CONSTANTS --- */
        constexpr static std::string_view OUTPUT_FILE_EXTENSION = ".scene";

        /* --- COPY SEMANTICS --- */
        SceneSerializeWizard(const SceneSerializeWizard&) = delete;
        SceneSerializeWizard& operator=(const SceneSerializeWizard&) = delete;

        /* --- MOVE SEMANTICS --- */
        SceneSerializeWizard(SceneSerializeWizard&&) = delete;
        SceneSerializeWizard& operator=(SceneSerializeWizard&&) = delete;

        /* --- DESTRUCTOR --- */
        ~SceneSerializeWizard() noexcept override = default;

    private:
        enum class SceneSerializeFormat : uint8
        {
            YAML
        };

        uint32 sceneFormatIndex = 0;
        const Scene* scene = nullptr;
        AssetMetadata metadata = { };

        bool Serialize(const ApplicationFrame& applicationFrame) noexcept;

    };

}
