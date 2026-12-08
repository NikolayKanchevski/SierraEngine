//
// Created by Nikolay Kanchevski on 24.10.25.
//

#pragma once

#include <SierraEngine/src/Assets/Materials/MaterialSerializer.h>

#include "../AssetSerializeWizard.h"

namespace SierraEngine
{

    struct MaterialSerializeWizardCreateInfo
    {
        const Sierra::PlatformContext& platformContext;
        const Sierra::Path* outputDirectoryPath = nullptr;
    };

    class MaterialSerializeWizard final : public AssetSerializeWizard
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit MaterialSerializeWizard(const MaterialSerializeWizardCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        [[nodiscard]] bool Draw(const ApplicationFrame& applicationFrame, const CommandFrame& commandFrame) override;

        /* --- CONSTANTS --- */
        constexpr static std::string_view OUTPUT_FILE_EXTENSION = ".material";

    private:
        enum class MaterialSerializeFormat : u8
        {
            YAML
        };

        u32 materialFormatIndex = 0;
        MaterialSerializeInfo serializeInfo = { };

        void DrawSettingsMenu();
        bool Serialize(const ApplicationFrame& applicationFrame);

    };

}