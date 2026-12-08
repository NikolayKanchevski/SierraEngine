//
// Created by Nikolay Kanchevski on 17.11.26.
//

#pragma once
#include <queue>

#include "Modal.h"

namespace SierraEngine
{

    class ModalManager final
    {
    public:
        /* --- CONSTRUCTORS --- */
        ModalManager() = default;

        /* --- POLLING METHODS --- */
        Modal& PushModal(std::unique_ptr<Modal>&& modal);
        void Draw(const ApplicationFrame& applicationFrame, const CommandFrame& commandFrame);

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsEmpty() const { return queue.empty(); }

    private:
        std::queue<std::unique_ptr<Modal>> queue = { };

    };

}