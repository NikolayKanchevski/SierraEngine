//
// Created by Nikolay Kanchevski on 15.11.26.
//

#pragma once

#include "../Core/Base.h"

namespace Sierra
{

    [[nodiscard]] SIERRA_API bool IsPathNameValid(std::string_view name);

    enum class [[nodiscard]] FileResult : u8
    {
        Unknown,
        Success,
        NotFound,
        AlreadyExists,
        PermissionDenied,
        ReadOnly,
        Corrupted,
        Locked,
        OutOfDiskSpace
    };

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API std::string_view FileResultToString(FileResult result);

    class SIERRA_API Path final
    {
    public:
        /* --- CONSTRUCTORS --- */
        Path() = default;
        Path(const char* path);
        Path(const std::string& path);
        Path(std::string_view path);
        Path(const std::filesystem::path& path);
        Path(std::filesystem::path&& path);

        /* --- POLLING METHODS --- */
        Path& ChangeFileName(std::string_view fileName);
        Path& ChangeStem(std::string_view stem);
        Path& ChangeExtension(std::string_view extension);
        Path& RemoveExtension();
        void Clear();

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsEmpty() const { return path.empty(); }
        [[nodiscard]] bool IsAbsolute() const { return path.is_absolute(); }
        [[nodiscard]] bool IsRelative() const { return path.is_relative(); }

        [[nodiscard]] bool HasParentPath() const;
        [[nodiscard]] bool HasFileName() const { return path.has_filename(); }
        [[nodiscard]] bool HasExtension() const { return path.has_extension(); }

        [[nodiscard]] bool IsAncestor(const Path& descendantPath) const;
        [[nodiscard]] bool IsNeighbor(const Path& neighborPath) const;

        [[nodiscard]] bool IsHidden() const;
        [[nodiscard]] bool IsWithinHiddenPath() const;

        [[nodiscard]] std::string GetString() const;
        [[nodiscard]] std::wstring GetWideString() const;

        [[nodiscard]] std::string GetStem() const;
        [[nodiscard]] std::string GetFileName() const;
        [[nodiscard]] std::string GetExtension() const;

        [[nodiscard]] Path GetParentPath() const;
        [[nodiscard]] Path GetNormalizedPath() const;

        [[nodiscard]] Path GetRelativePath(const Path& basePath) const;
        [[nodiscard]] const std::filesystem::path& GetStandardPath() const { return path; }

        /* --- ITERATORS --- */
        [[nodiscard]] std::filesystem::path::iterator begin() const { return path.begin(); }
        [[nodiscard]] std::filesystem::path::iterator end() const { return path.end(); }

        /* --- OPERATORS --- */
        [[nodiscard]] operator std::string() const { return GetString(); }
        [[nodiscard]] operator std::wstring() const { return GetWideString(); }
        [[nodiscard]] operator std::filesystem::path() const { return path; }

        [[nodiscard]] Path operator/(const Path& other) const;
        Path& operator/=(const Path& other);

        [[nodiscard]] bool operator==(const Path& other) const { return path == other.path; }

    private:
        std::filesystem::path path = { };

    };

}