//
// Created by Nikolay Kanchevski on 19.09.24.
//

#include "UnixFileManager.h"

#include <fcntl.h>
#include <pwd.h>
#include <unistd.h>
#include <sys/stat.h>

#include "UnixFileStream.h"

namespace Sierra
{

    namespace
    {
        [[nodiscard]] FileResult ErrnoToFileResult(const int errorCode)
        {
            switch (errorCode)
            {
                case 0:                     return FileResult::Success;
                case ENOENT:
                case ENOTDIR:               return FileResult::NotFound;
                case EEXIST:                return FileResult::AlreadyExists;
                case EACCES:
                case EPERM:                 return FileResult::PermissionDenied;
                case EROFS:                 return FileResult::ReadOnly;
                case ETXTBSY:
                case EBUSY:                 return FileResult::Locked;
                case EFBIG:
                case ENOSPC:
                case EDQUOT:                return FileResult::OutOfDiskSpace;
                default:                    break;
            }

            return FileResult::Unknown;
        }

        [[nodiscard]] int StreamAccessToFlags(const StreamAccess access)
        {
            int flags = 0;
            switch (access)
            {
                case StreamAccess::ReadOnly:      { flags |= O_RDONLY; break; }
                case StreamAccess::WriteOnly:     { flags |= O_WRONLY; break; }
                case StreamAccess::ReadWrite:     { flags |= O_RDWR;   break; }
            }

            return flags;
        }

        [[nodiscard]] int FileStreamBufferingToFlags(const FileStreamBuffering buffering)
        {
            return buffering == FileStreamBuffering::Unbuffered ? O_SYNC | O_DIRECT : 0;
        }

        [[nodiscard]] FileResult CreateDirectories(const Path& directoryPath)
        {
            if (directoryPath.IsEmpty())
                return FileResult::Success;

            std::error_code errorCode = { };
            std::filesystem::create_directories(directoryPath.GetStandardPath(), errorCode);
            return ErrnoToFileResult(errorCode.value());
        }

        [[nodiscard]] FileResult CopyPathContents(const Path& sourcePath, const Path& destinationPath)
        {
            std::error_code errorCode = { };
            std::filesystem::copy(sourcePath.GetStandardPath(), destinationPath.GetStandardPath(), std::filesystem::copy_options::recursive, errorCode);
            return ErrnoToFileResult(errorCode.value());
        }
    }

    /* --- POLLING METHODS --- */

    bool UnixFileManager::PathExists(const Path& path) const
    {

        struct stat status = { };
        return stat(path.GetStandardPath().c_str(), &status) == 0;
    }

    FileResult UnixFileManager::CreateFile(const Path& filePath, const PathConflictPolicy conflictPolicy) const
    {
        if (const FileResult result = FileManager::CreateFile(filePath, conflictPolicy); result != FileResult::Success)
            return result;

        Path resolvedFilePath = filePath;
        if (const FileResult result = ResolvePathConflict(filePath, conflictPolicy, resolvedFilePath); result != FileResult::Success)
            return result;

        // NOTE: Parent directories are created without a conflict policy, as resolving one would delete them (along with their contents) when they already exist
        if (const FileResult result = CreateDirectories(resolvedFilePath.GetParentPath()); result != FileResult::Success)
            return result;

        const int fileDescriptor = open(resolvedFilePath.GetStandardPath().c_str(), O_CREAT | O_WRONLY | O_CLOEXEC, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH);

        if (fileDescriptor == -1)
            return ErrnoToFileResult(errno);

        close(fileDescriptor);
        return FileResult::Success;
    }

    FileResult UnixFileManager::CreateDirectory(const Path& directoryPath, const PathConflictPolicy conflictPolicy) const
    {
        if (const FileResult result = FileManager::CreateDirectory(directoryPath, conflictPolicy); result != FileResult::Success)
            return result;

        Path resolvedDirectoryPath = directoryPath;
        if (const FileResult result = ResolvePathConflict(directoryPath, conflictPolicy, resolvedDirectoryPath); result != FileResult::Success)
            return result;

        return CreateDirectories(resolvedDirectoryPath);
    }

    FileResult UnixFileManager::CopyPath(const Path& sourcePath, const Path& destinationPath, const PathConflictPolicy conflictPolicy) const
    {
        if (const FileResult result = FileManager::CopyPath(sourcePath, destinationPath, conflictPolicy); result != FileResult::Success)
            return result;

        const Path destinationItemPath = destinationPath / sourcePath.GetFileName();

        Path resolvedPath = destinationItemPath;
        if (const FileResult result = ResolvePathConflict(destinationItemPath, conflictPolicy, resolvedPath); result != FileResult::Success)
            return result;

        if (const FileResult result = CreateDirectories(destinationPath); result != FileResult::Success)
            return result;

        return CopyPathContents(sourcePath, resolvedPath);
    }

    FileResult UnixFileManager::RenamePath(const Path& path, const std::string_view name) const
    {
        // NOTE: Base implementation makes sure nothing exists under the new name, as rename() would otherwise silently replace it
        if (const FileResult result = FileManager::RenamePath(path, name); result != FileResult::Success)
            return result;


        if (rename(path.GetStandardPath().c_str(), (path.GetParentPath() / name).GetStandardPath().c_str()) != 0)
            return ErrnoToFileResult(errno);

        return FileResult::Success;
    }

    FileResult UnixFileManager::MovePath(const Path& sourcePath, const Path& destinationPath, const PathConflictPolicy conflictPolicy) const
    {
        if (const FileResult result = FileManager::MovePath(sourcePath, destinationPath, conflictPolicy); result != FileResult::Success)
            return result;

        const Path destinationItemPath = destinationPath / sourcePath.GetFileName();

        Path resolvedPath = destinationItemPath;
        if (const FileResult result = ResolvePathConflict(destinationItemPath, conflictPolicy, resolvedPath); result != FileResult::Success)
            return result;

        if (const FileResult result = CreateDirectories(destinationPath); result != FileResult::Success)
            return result;


        if (rename(sourcePath.GetStandardPath().c_str(), resolvedPath.GetStandardPath().c_str()) == 0)
            return FileResult::Success;

        if (errno != EXDEV)
            return ErrnoToFileResult(errno);

        // Paths cannot be renamed across file systems, so they are copied over and then deleted instead
        if (const FileResult result = CopyPathContents(sourcePath, resolvedPath); result != FileResult::Success)
            return result;

        return DeletePath(sourcePath);
    }

    FileResult UnixFileManager::DeletePath(const Path& path) const
    {
        if (const FileResult result = FileManager::DeletePath(path); result != FileResult::Success)
            return result;

        std::error_code errorCode = { };
        std::filesystem::remove_all(path.GetStandardPath(), errorCode);

        return ErrnoToFileResult(errorCode.value());
    }

    FileResult UnixFileManager::OpenFileStream(const FileStreamOpenInfo& openInfo, std::unique_ptr<FileStream>& outFileStream) const
    {
        if (!IsFile(openInfo.filePath))
            return FileResult::NotFound;

        const int fileDescriptor = open(openInfo.filePath.GetStandardPath().c_str(), StreamAccessToFlags(openInfo.access) | FileStreamBufferingToFlags(openInfo.buffering) | O_CLOEXEC);

        if (fileDescriptor == -1)
            return ErrnoToFileResult(errno);

        outFileStream = std::make_unique<UnixFileStream>(fileDescriptor, openInfo);
        return FileResult::Success;
    }

    FileResult UnixFileManager::EnumeratePaths(const Path& path, const PathEnumerationPredicate& Predicate) const
    {
        if (const FileResult result = FileManager::EnumeratePaths(path, Predicate); result != FileResult::Success)
            return result;

        if (!IsDirectory(path))
        {
            Predicate(path);
            return FileResult::Success;
        }

        std::error_code errorCode = { };
        std::filesystem::recursive_directory_iterator iterator(path.GetStandardPath(), std::filesystem::directory_options::skip_permission_denied, errorCode);
        const std::filesystem::recursive_directory_iterator end;

        while (errorCode.value() == 0 && iterator != end)
        {
            if (Predicate(iterator->path()))
            {
                iterator.disable_recursion_pending();
            }

            iterator.increment(errorCode);
        }

        return ErrnoToFileResult(errorCode.value());
    }

    /* --- GETTER METHODS --- */

    bool UnixFileManager::IsFile(const Path& path) const
    {

        struct stat status = { };
        return stat(path.GetStandardPath().c_str(), &status) == 0 && S_ISREG(status.st_mode);
    }

    bool UnixFileManager::IsDirectory(const Path& path) const
    {

        struct stat status = { };
        return stat(path.GetStandardPath().c_str(), &status) == 0 && S_ISDIR(status.st_mode);
    }

    FileResult UnixFileManager::GetPathMetadata(const Path& path, PathMetadata& outMetadata) const
    {

        struct stat status = { };
        if (stat(path.GetStandardPath().c_str(), &status) != 0)
            return ErrnoToFileResult(errno);

        outMetadata =
        {
            .itemCount = 1,
            .memorySize = static_cast<size>(status.st_size),
            .timeCreated = { std::chrono::system_clock::from_time_t(status.st_ctime) },
            .timeLastModified = { std::chrono::system_clock::from_time_t(status.st_mtime) }
        };

        if (S_ISDIR(status.st_mode))
        {
            u32 itemCount = 0;

            std::error_code errorCode = { };
            std::filesystem::directory_iterator iterator(path.GetStandardPath(), errorCode);
            const std::filesystem::directory_iterator end;

            for (; errorCode.value() == 0 && iterator != end; iterator.increment(errorCode))
            {
                itemCount++;
            }

            outMetadata.itemCount = itemCount;
        }

        return FileResult::Success;
    }

    Path UnixFileManager::GetApplicationDirectoryPath() const
    {
        return GetExecutableDirectoryPath();
    }

    Path UnixFileManager::GetExecutableDirectoryPath() const
    {
        std::error_code errorCode = { };
        const std::filesystem::path executablePath = std::filesystem::read_symlink("/proc/self/exe", errorCode);
        return executablePath.parent_path();
    }

    Path UnixFileManager::GetResourcesDirectoryPath() const
    {
        return GetExecutableDirectoryPath() / "Resources";
    }

    Path UnixFileManager::GetHomeDirectoryPath() const
    {
        return "/home";
    }

    Path UnixFileManager::GetUserDirectoryPath() const
    {
        if (const char* const homePath = std::getenv("HOME"); homePath != nullptr)
            return homePath;

        if (const passwd* const user = getpwuid(getuid()); user != nullptr)
            return user->pw_dir;

        return { };
    }

    Path UnixFileManager::GetTemporaryDirectoryPath() const
    {
        std::error_code errorCode = { };
        return std::filesystem::temp_directory_path(errorCode);
    }

    Path UnixFileManager::GetCachesDirectoryPath() const
    {
        return GetUserDirectoryPath() / ".cache";
    }

    Path UnixFileManager::GetDesktopDirectoryPath() const
    {
        return GetUserDirectoryPath() / "Desktop";
    }

    Path UnixFileManager::GetDownloadsDirectoryPath() const
    {
        return GetUserDirectoryPath() / "Downloads";
    }

    Path UnixFileManager::GetDocumentsDirectoryPath() const
    {
        return GetUserDirectoryPath() / "Documents";
    }

    Path UnixFileManager::GetPicturesDirectoryPath() const
    {
        return GetUserDirectoryPath() / "Pictures";
    }

    Path UnixFileManager::GetMusicDirectoryPath() const
    {
        return GetUserDirectoryPath() / "Music";
    }

    Path UnixFileManager::GetVideosDirectoryPath() const
    {
        return GetUserDirectoryPath() / "Videos";
    }

}
