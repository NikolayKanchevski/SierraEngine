//
// Created by Nikolay Kanchevski on 27.12.23.
//

#include "FileManager.h"

namespace Sierra
{

    namespace
    {
        [[nodiscard]] Path GetCanonicalPath(const Path& path)
        {
            std::error_code errorCode = { };
            std::filesystem::path canonicalPath = std::filesystem::weakly_canonical(path.GetStandardPath(), errorCode);
            return errorCode ? path.GetNormalizedPath() : Path(std::move(canonicalPath));
        }

        FileResult ValidatePathTransfer(const FileManager& fileManager, const Path& sourcePath, const Path& destinationPath, const PathConflictPolicy conflictPolicy)
        {
            if (!fileManager.PathExists(sourcePath))
                return FileResult::NotFound;

            const Path canonicalSourcePath = GetCanonicalPath(sourcePath);
            const Path canonicalDestinationItemPath = GetCanonicalPath(destinationPath / sourcePath.GetFileName());

            // NOTE: A directory cannot be transferred into itself
            if (canonicalSourcePath.IsAncestor(canonicalDestinationItemPath))
                return FileResult::Unknown;

            // NOTE: A path can be transferred onto itself only by keeping both, as overwriting it would delete it before the transfer
            if (canonicalSourcePath == canonicalDestinationItemPath && conflictPolicy != PathConflictPolicy::KeepBoth)
                return FileResult::AlreadyExists;

            return FileResult::Success;
        }
    }

    /* --- POLLING METHODS --- */

    FileResult FileManager::CreateFile(const Path&, const PathConflictPolicy) const
    {
        return FileResult::Success;
    }

    FileResult FileManager::CreateDirectory(const Path&, const PathConflictPolicy) const
    {
        return FileResult::Success;
    }

    FileResult FileManager::CopyPath(const Path& sourcePath, const Path& destinationDirectoryPath, const PathConflictPolicy conflictPolicy) const
    {
        return ValidatePathTransfer(*this, sourcePath, destinationDirectoryPath, conflictPolicy);
    }

    FileResult FileManager::RenamePath(const Path& path, const std::string_view name) const
    {
        if (!PathExists(path))
            return FileResult::NotFound;

        if (PathExists(path.GetParentPath() / name))
            return FileResult::AlreadyExists;

        return FileResult::Success;
    }

    FileResult FileManager::MovePath(const Path& sourcePath, const Path& destinationDirectoryPath, const PathConflictPolicy conflictPolicy) const
    {
        return ValidatePathTransfer(*this, sourcePath, destinationDirectoryPath, conflictPolicy);
    }

    FileResult FileManager::DeletePath(const Path& path) const
    {
        if (!PathExists(path))
            return FileResult::NotFound;

        return FileResult::Success;
    }

    FileResult FileManager::EnumeratePaths(const Path& path, const PathEnumerationPredicate&) const
    {
        if (!PathExists(path))
            return FileResult::NotFound;

        return FileResult::Success;
    }

    FileResult FileManager::WriteFile(const Path& filePath, const std::span<const u8> memory, const PathConflictPolicy conflictPolicy) const
    {
        Path resolvedFilePath = filePath;
        if (const FileResult result = ResolvePathConflict(filePath, conflictPolicy, resolvedFilePath); result != FileResult::Success)
            return result;

        // NOTE: Conflict has already been resolved, so nothing exists at the resolved path, and the file gets created empty
        if (const FileResult result = CreateFile(resolvedFilePath, PathConflictPolicy::KeepExisting); result != FileResult::Success)
            return result;

        std::unique_ptr<FileStream> stream = nullptr;
        if (const FileResult result = OpenFileStream({ .filePath = resolvedFilePath, .access = StreamAccess::WriteOnly }, stream); result != FileResult::Success)
            return result;

        // Streams opened here have matching access and no offset, so writing only fails on I/O errors
        if (const StreamResult result = stream->Write(memory); result != StreamResult::Success)
        {
            SR_WARNING("Could not write file [{0}]: {1}", resolvedFilePath.GetString(), StreamResultToString(result));
            return FileResult::Unknown;
        }

        return FileResult::Success;
    }

    FileResult FileManager::ReadFile(const Path& filePath, std::vector<u8>& outMemory) const
    {
        std::unique_ptr<FileStream> stream = nullptr;
        if (const FileResult result = OpenFileStream({ .filePath = filePath, .access = StreamAccess::ReadOnly }, stream); result != FileResult::Success)
            return result;

        // Streams opened here have matching access, so reading only fails on I/O errors
        if (const StreamResult result = stream->ReadAll(outMemory); result != StreamResult::Success)
        {
            SR_WARNING("Could not read file [{0}]: {1}", filePath.GetString(), StreamResultToString(result));
            return FileResult::Unknown;
        }

        return FileResult::Success;
    }

    /* --- POLLING METHODS --- */

    FileResult FileManager::ResolvePathConflict(const Path& path, const PathConflictPolicy conflictPolicy, Path& outResolvedPath) const
    {
        outResolvedPath = path;
        if (!PathExists(path))
            return FileResult::Success;

        switch (conflictPolicy)
        {
            case PathConflictPolicy::Overwrite:
            {
                return DeletePath(path);
            }
            case PathConflictPolicy::KeepExisting:
            {
                return FileResult::AlreadyExists;
            }
            case PathConflictPolicy::KeepBoth:
            {
                const std::string stem = path.GetStem();
                const std::string extension = path.GetExtension();

                u32 copyIndex = 0;
                do
                {
                    outResolvedPath.ChangeFileName(SR_FORMAT("{0}_{1}{2}", stem, copyIndex, extension));
                    copyIndex++;
                }
                while (PathExists(outResolvedPath));
                break;
            }
        }

        return FileResult::Success;
    }

}
