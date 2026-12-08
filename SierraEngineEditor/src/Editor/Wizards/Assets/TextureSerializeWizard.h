//
// Created by Nikolay Kanchevski on 7.11.24.
//

#pragma once

#include <SierraEngine/src/Assets/Textures/TextureSerializer.h>

#include "../FileInputWizard.h"
#include "../AssetSerializeWizard.h"

#include "../../Previews/ImagePreviewer.h"

namespace SierraEngine
{

    struct TextureSerializeWizardCreateInfo
    {
        const Sierra::PlatformContext& platformContext;
        const Sierra::Path* inputFilePath = nullptr;
        const Sierra::Path* outputDirectoryPath = nullptr;
    };

    class TextureSerializeWizard final : public FileInputWizard, public AssetSerializeWizard
    {
    public:
        /* --- CONSTANTS --- */
        constexpr static std::array<std::string_view, 4> INPUT_FILE_EXTENSIONS = { ".jpg", ".jpeg", ".png", ".hdr" };
        constexpr static std::string_view OUTPUT_FILE_EXTENSION = ".texture";

        /* --- CONSTRUCTORS --- */
        explicit TextureSerializeWizard(const TextureSerializeWizardCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        [[nodiscard]] bool Draw(const ApplicationFrame& applicationFrame, const CommandFrame& commandFrame) override;

    protected:
        /* --- SETTER METHODS --- */
        void SetInputFilePath(const Sierra::Path& inputFilePath) override;

    private:
        constexpr static u32 MAX_LAYER_COUNT = 16;

        enum class TextureSerializeFormat : u8
        {
            YAML
        };

        enum class LevelOptions : bool
        {
            None,
            Load
        };

        struct ImageLayerData
        {
            Sierra::Path filePath = { };
            std::optional<ImagePreview> preview = std::nullopt;
            bool previewOutdated = false;
        };

        struct ImageLevelData
        {
            std::vector<LoadedImage> images = { }; // One per layer, kept contiguous so levels can be handed to the serializer without copying
            std::vector<ImageLayerData> layers = { };
        };

        TextureSerializeInfo serializeInfo = { };
        u32 textureFormatIndex = 0;

        u32 layerCount = 1;
        LevelOptions levelOptions = LevelOptions::None;
        std::vector<ImageLevelData> levels = { };

        std::optional<Sierra::Path> pendingInputFilePath = std::nullopt;
        void LoadInputFile(const ApplicationFrame& applicationFrame, const CommandFrame& commandFrame, const Sierra::Path& inputFilePath);
        void LoadLayer(const ApplicationFrame& applicationFrame, ImageLevelData& level, u32 levelIndex, u32 layerIndex, const Sierra::Path& filePath);

        [[nodiscard]] const LoadedImage& GetRootImage() const { return levels.front().images.front(); }
        [[nodiscard]] u32 GetLevelCount() const;
        [[nodiscard]] u32x2 GetLevelDimensions(u32 levelIndex) const;
        [[nodiscard]] bool FitsLevel(const LoadedImage& image, u32 levelIndex) const;

        void ResizeLevels(const CommandFrame& commandFrame);
        void UpdatePreviews(const CommandFrame& commandFrame);
        void FreePreviews(const CommandFrame& commandFrame);
        [[nodiscard]] bool Serialize(const ApplicationFrame& applicationFrame) const;

        void DrawSettingsMenu();
        void DrawSerializeInfoMenu();
        void DrawExtrasMenu(const ApplicationFrame& applicationFrame, const CommandFrame& commandFrame);
        void DrawLevel(const ApplicationFrame& applicationFrame, ImageLevelData& level, u32 levelIndex);

    };

}
