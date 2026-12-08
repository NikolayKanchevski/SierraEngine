//
// Created by Nikolay Kanchevski on 15.11.26.
//

#pragma once

#include "../Modal.h"

namespace SierraEngine
{

    using ConfirmationDialogActionCallback = std::function<void()>;

    struct ConfirmationDialogCreateInfo
    {
        std::string_view title = "Confirmation";
        std::string_view text = "Are you sure?";

        std::string_view confirmationText = "Confirm";
        bool destructive = true;

        ConfirmationDialogActionCallback ActionCallback = nullptr;
    };

    class ConfirmationDialog final : public Modal
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit ConfirmationDialog(const ConfirmationDialogCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        [[nodiscard]] bool Draw(const ApplicationFrame& applicationFrame, const CommandFrame& commandFrame) override;

    private:
        std::string title = { };
        std::string text = { };
        std::string confirmationText = { };
        bool destructive = false;

        ConfirmationDialogActionCallback ActionCallback = { };

    };

}
