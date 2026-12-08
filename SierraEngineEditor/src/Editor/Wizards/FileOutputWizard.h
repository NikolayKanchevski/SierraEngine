//
// Created by Nikolay Kanchevski on 22.10.25.
//

#pragma once

#include "../Modal.h"

#include "../Widgets/ImGuiWidgets.h"

namespace SierraEngine
{

    struct FileOutputWizardCreateInfo
    {
        std::span<const std::string_view> inputFileExtensions = { };
        const Sierra::Path* inputFilePath = nullptr;

        std::string_view outputFileExtension = { };
        const Sierra::Path* outputDirectoryPath = nullptr;
    };

    class FileOutputWizard : public virtual Modal
    {
    protected:
        /* --- CONSTRUCTORS --- */
        explicit FileOutputWizard(const FileOutputWizardCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        bool DrawFileOutputFooter(const Sierra::PlatformContext& platformContext, u32& formatIndex, std::span<const ImGuiDropdownOption> formatOptions);

        /* --- SETTER METHODS --- */
        virtual void SetOutputFilePath(const Sierra::Path& inputFilePath);

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string_view GetOutputFileExtension() const { return outputFileExtension; }
        [[nodiscard]] const Sierra::Path& GetOutputFilePath() const { return outputFilePath; }

    private:
        Sierra::Path outputFilePath = { };
        std::string_view outputFileExtension = { };

    };

}