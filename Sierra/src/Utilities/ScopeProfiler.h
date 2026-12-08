//
// Created by Nikolay Kanchevski on 15.11.26.
//

#pragma once

#include "../Core/API.h"

namespace Sierra
{

    class SIERRA_API ScopeProfiler final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit ScopeProfiler(std::source_location location = std::source_location::current());

        /* --- COPY SEMANTICS --- */
        ScopeProfiler(const ScopeProfiler&) = delete;
        ScopeProfiler& operator=(const ScopeProfiler&) = delete;

        /* --- DESTRUCTOR --- */
        ~ScopeProfiler();

    private:
        std::string_view scopeName = { };
        const std::chrono::time_point<std::chrono::high_resolution_clock> startTime = { };

    };

}