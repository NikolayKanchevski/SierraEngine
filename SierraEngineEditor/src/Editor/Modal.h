//
// Created by Nikolay Kanchevski on 7.11.24.
//

#pragma once

#include <SierraEngine/src/Rendering/CommandFrame.h>

#include "../Core/ApplicationFrame.h"

namespace SierraEngine
{

    class Modal
    {
    public:
        /* --- POLLING METHODS --- */
        [[nodiscard]] virtual bool Draw(const ApplicationFrame& applicationFrame, const CommandFrame& commandFrame) = 0;

        /* --- COPY SEMANTICS --- */
        Modal(const Modal&) = delete;
        Modal& operator=(const Modal&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~Modal() = default;

    protected:
        /* --- CONSTRUCTORS --- */
        Modal() = default;

        /* --- POLLING METHODS --- */
        bool BeginWizard(std::string_view title) const;
        void EndWizard() const;

    };

}