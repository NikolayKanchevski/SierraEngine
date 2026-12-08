//
// Created by Nikolay Kanchevski on 22.10.25.
//

#pragma once

#include "../Modal.h"

namespace SierraEngine
{

    struct FileInputWizardCreateInfo
    {
        std::span<const std::string_view> inputFileExtensions = { };
        const Sierra::Path* inputFilePath = nullptr;

        std::string_view outputFileExtension = { };
        const Sierra::Path* outputDirectoryPath = nullptr;
    };

    class FileInputWizard : public virtual Modal
    {
    protected:
        /* --- CONSTRUCTORS --- */
        explicit FileInputWizard(const FileInputWizardCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void DrawFileInputHeader(const Sierra::PlatformContext& platformContext);

        /* --- SETTER METHODS --- */
        virtual void SetInputFilePath(const Sierra::Path& inputFilePath);

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::span<const std::string_view> GetInputFileExtensions() const { return inputFileExtensions; }
        [[nodiscard]] const Sierra::Path& GetInputFilePath() const { return inputFilePath; }

    private:
        Sierra::Path inputFilePath = { };
        std::span<const std::string_view> inputFileExtensions = { };

    };

}