//
// Created by Nikolay Kanchevski on 07.08.24.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_WINDOWS
    #error "Including the Win32FileManager.h file is only allowed in Windows builds!"
#endif

#include "../FileManager.h"

namespace Sierra
{

    class SIERRA_API Win32FileManager final : public FileManager
    {
    public:
        /* --- CONSTRUCTORS --- */
        Win32FileManager() = default;

        /* --- POLLING METHODS --- */
        [[nodiscard]] bool PathExists(const Path& path) const override;
        [[nodiscard]] PathResult CreateFile(const Path& filePath, PathConflictPolicy conflictPolicy) const override;
        [[nodiscard]] PathResult CreateDirectory(const Path& directoryPath, PathConflictPolicy conflictPolicy) const override;

        [[nodiscard]] PathResult CopyPath(const Path& sourcePath, const Path& destinationPath, PathConflictPolicy conflictPolicy) const override;
        [[nodiscard]] PathResult RenamePath(const Path& path, std::string_view name) const override;
        [[nodiscard]] PathResult MovePath(const Path& sourcePath, const Path& destinationPath, PathConflictPolicy conflictPolicy) const override;
        [[nodiscard]] PathResult DeletePath(const Path& path) const override;

        [[nodiscard]] PathResult OpenFileStream(const FileStreamOpenInfo& openInfo, std::unique_ptr<FileStream>& outFileStream) const override;
        PathResult EnumeratePaths(const Path& path, const PathEnumerationPredicate& Predicate) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsFile(const Path& path) const override;
        [[nodiscard]] bool IsDirectory(const Path& path) const override;
        [[nodiscard]] PathResult GetPathMetadata(const Path& path, PathMetadata& outMetadata) const override;

        [[nodiscard]] Path GetApplicationDirectoryPath() const override;
        [[nodiscard]] Path GetExecutableDirectoryPath() const override;
        [[nodiscard]] Path GetResourcesDirectoryPath() const override;

        [[nodiscard]] Path GetHomeDirectoryPath() const override;
        [[nodiscard]] Path GetUserDirectoryPath() const override;
        [[nodiscard]] Path GetTemporaryDirectoryPath() const override;
        [[nodiscard]] Path GetCachesDirectoryPath() const override;

        [[nodiscard]] Path GetDesktopDirectoryPath() const override;
        [[nodiscard]] Path GetDownloadsDirectoryPath() const override;
        [[nodiscard]] Path GetDocumentsDirectoryPath() const override;
        [[nodiscard]] Path GetPicturesDirectoryPath() const override;
        [[nodiscard]] Path GetMusicDirectoryPath() const override;
        [[nodiscard]] Path GetVideosDirectoryPath() const override;

    };

}
