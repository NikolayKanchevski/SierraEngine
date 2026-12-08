//
// Created by Nikolay Kanchevski on 8.10.25.
//

#pragma once

#include <Sierra/src/Files/Path.h>

namespace SierraEngine
{

    struct ProjectCreateInfo
    {
        const Sierra::Path& directoryPath = { };
    };

    class Project final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit Project(const ProjectCreateInfo& createInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] const Sierra::Path& GetDirectoryPath() const { return directoryPath; }
        [[nodiscard]] Sierra::Path GetAssetDirectoryPath() const { return directoryPath / "Assets"; }
        [[nodiscard]] Sierra::Path GetDataDirectoryPath() const { return directoryPath / "Data"; }

    private:
        Sierra::Path directoryPath = { };

    };

}