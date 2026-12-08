//
// Created by Nikolay Kanchevski on 11.08.23.
//

#pragma once

#include <spdlog/spdlog.h>

#include "API.h"

namespace Sierra
{

    class SIERRA_API Logger final
    {
    public:
        /* --- GETTER METHODS --- */
        #if defined(SR_LIBRARY_IMPLEMENTATION)
            [[nodiscard]] static spdlog::logger& GetCoreLogger();
        #endif
        [[nodiscard]] static spdlog::logger& GetApplicationLogger();

        /* --- COPY SEMANTICS --- */
        Logger(const Logger&) = delete;
        Logger& operator=(const Logger&) = delete;

    private:
        friend class Application;
        static void Initialize(std::string_view applicationName);

    };

}