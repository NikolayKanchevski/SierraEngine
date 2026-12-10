//
// Created by Nikolay Kanchevski on 27.06.24.
//

#include "FoundationFileManager.h"

#include "FoundationFileStream.h"

namespace Sierra
{

    namespace
    {
        NSURL* PathToNSURL(const Path& path)
        {
            NSString* pathString = [NSString stringWithCString: path.GetString().data() encoding: NSUTF8StringEncoding];
            return [[NSURL alloc] initFileURLWithPath: pathString];
        }

        FileResult NSErrorToPathOperationResult(const NSError* error)
        {
            if (error == nil || error.code == 0)
                return FileResult::Success;

            switch (error.code)
            {
                case NSFileLockingError:                            return FileResult::Locked;
                case NSFileReadNoPermissionError:
                case NSFileWriteNoPermissionError:                  return FileResult::PermissionDenied;
                case NSFileReadCorruptFileError:                    return FileResult::Corrupted;
                case NSFileNoSuchFileError:
                case NSFileReadNoSuchFileError:                     return FileResult::NotFound;
                case NSFileReadTooLargeError:
                case NSFileWriteOutOfSpaceError:                    return FileResult::OutOfDiskSpace;
                case NSFileWriteFileExistsError:                    return FileResult::AlreadyExists;
                case NSFileWriteVolumeReadOnlyError:                return FileResult::ReadOnly;

                case NSFileReadUnknownError:
                case NSFileWriteUnknownError:
                case NSFileReadInvalidFileNameError:
                case NSFileReadInapplicableStringEncodingError:
                case NSFileReadUnsupportedSchemeError:
                case NSFileReadUnknownStringEncodingError:
                case NSFileWriteInvalidFileNameError:
                case NSFileWriteInapplicableStringEncodingError:
                case NSFileWriteUnsupportedSchemeError:
                default:                                            break;
            }

            return FileResult::Unknown;
        }
    }

    /* --- CONSTRUCTORS --- */

    FoundationFileManager::FoundationFileManager(const FoundationFileManagerCreateInfo &createInfo)
        : fileManager(createInfo.fileManager)
    {

    }

    /* --- POLLING METHODS --- */

    bool FoundationFileManager::PathExists(const Path& path) const
    {
        const std::string pathString = path;
        return [fileManager fileExistsAtPath: [NSString stringWithCString: pathString.data() encoding: NSUTF8StringEncoding]];
    }

    FileResult FoundationFileManager::CreateFile(const Path& filePath, const PathConflictPolicy conflictPolicy) const
    {
        if (const FileResult result = FileManager::CreateFile(filePath, conflictPolicy); result != FileResult::Success)
            return result;

        Path resolvedFilePath = filePath;
        if (const FileResult result = ResolvePathConflict(filePath, conflictPolicy, resolvedFilePath); result != FileResult::Success)
            return result;

        // NOTE: Parent directory is created without overwriting, as that would delete it (along with its contents) when it already exists
        if (const FileResult result = CreateDirectory(resolvedFilePath.GetParentPath(), PathConflictPolicy::KeepExisting); result != FileResult::Success && result != FileResult::AlreadyExists)
            return result;

        const std::string pathString = resolvedFilePath.GetString();
        NSString* path = [NSString stringWithCString: pathString.data() encoding: NSUTF8StringEncoding];

        const BOOL success = [fileManager createFileAtPath: path contents: [NSData data] attributes: nil];
        return success ? FileResult::Success : FileResult::Unknown;
    }

    FileResult FoundationFileManager::CreateDirectory(const Path& directoryPath, const PathConflictPolicy conflictPolicy) const
    {
        if (const FileResult result = FileManager::CreateDirectory(directoryPath, conflictPolicy); result != FileResult::Success)
            return result;

        Path resolvedDirectoryPath = directoryPath;
        if (const FileResult result = ResolvePathConflict(directoryPath, conflictPolicy, resolvedDirectoryPath); result != FileResult::Success)
            return result;

        NSURL* URL = PathToNSURL(resolvedDirectoryPath);

        NSError* error = nil;
        [fileManager createDirectoryAtURL: URL withIntermediateDirectories: YES attributes: nil error: &error];
        [URL release];

        return NSErrorToPathOperationResult(error);
    }

    FileResult FoundationFileManager::CopyPath(const Path& sourcePath, const Path& destinationPath, const PathConflictPolicy conflictPolicy) const
    {
        if (const FileResult result = FileManager::CopyPath(sourcePath, destinationPath, conflictPolicy); result != FileResult::Success)
            return result;

        const Path destinationItemPath = destinationPath / sourcePath.GetFileName();

        Path resolvedPath = destinationItemPath;
        if (const FileResult result = ResolvePathConflict(destinationItemPath, conflictPolicy, resolvedPath); result != FileResult::Success)
            return result;

        // NOTE: Only the destination directory is created beforehand, as copying fails when an item already exists at the resolved path
        if (const FileResult result = CreateDirectory(destinationPath, PathConflictPolicy::KeepExisting); result != FileResult::Success && result != FileResult::AlreadyExists)
            return result;

        NSURL* sourceURL = PathToNSURL(sourcePath);
        NSURL* destinationURL = PathToNSURL(resolvedPath);

        NSError* error = nil;
        [fileManager copyItemAtURL: sourceURL toURL: destinationURL error: &error];

        [sourceURL release];
        [destinationURL release];

        return NSErrorToPathOperationResult(error);
    }

    FileResult FoundationFileManager::RenamePath(const Path& path, const std::string_view name) const
    {
        if (const FileResult result = FileManager::RenamePath(path, name); result != FileResult::Success)
            return result;

        NSURL* sourceURL = PathToNSURL(path);
        NSURL* destinationURL = PathToNSURL(path.GetParentPath() / name);

        NSError* error = nil;
        [fileManager moveItemAtURL: sourceURL toURL: destinationURL error: &error];

        [sourceURL release];
        [destinationURL release];

        return NSErrorToPathOperationResult(error);
    }

    FileResult FoundationFileManager::MovePath(const Path& sourcePath, const Path& destinationPath, const PathConflictPolicy conflictPolicy) const
    {
        if (const FileResult result = FileManager::MovePath(sourcePath, destinationPath, conflictPolicy); result != FileResult::Success)
            return result;

        const Path destinationItemPath = destinationPath / sourcePath.GetFileName();

        Path resolvedPath = destinationItemPath;
        if (const FileResult result = ResolvePathConflict(destinationItemPath, conflictPolicy, resolvedPath); result != FileResult::Success)
            return result;

        // NOTE: Only the destination directory is created beforehand, as moving fails when an item already exists at the resolved path
        if (const FileResult result = CreateDirectory(destinationPath, PathConflictPolicy::KeepExisting); result != FileResult::Success && result != FileResult::AlreadyExists)
            return result;

        NSURL* sourceURL = PathToNSURL(sourcePath);
        NSURL* destinationURL = PathToNSURL(resolvedPath);

        NSError* error = nil;
        [fileManager moveItemAtURL: sourceURL toURL: destinationURL error: &error];

        [sourceURL release];
        [destinationURL release];

        return NSErrorToPathOperationResult(error);
    }

    FileResult FoundationFileManager::DeletePath(const Path& path) const
    {
        if (const FileResult result = FileManager::DeletePath(path); result != FileResult::Success)
            return result;

        NSURL* URL = PathToNSURL(path);

        NSError* error = nullptr;
        [fileManager removeItemAtURL: URL error: &error];
        [URL release];

        return NSErrorToPathOperationResult(error);
    }

    FileResult FoundationFileManager::OpenFileStream(const FileStreamOpenInfo& openInfo, std::unique_ptr<FileStream>& outFileStream) const
    {
        if (!PathExists(openInfo.filePath) || !IsFile(openInfo.filePath))
            return FileResult::NotFound;

        NSURL* URL = PathToNSURL(openInfo.filePath);
        NSFileHandle* fileHandle = nil;

        NSError* error = nil;
        switch (openInfo.access)
        {
            case StreamAccess::ReadOnly:      { fileHandle = [NSFileHandle fileHandleForReadingFromURL: URL error: &error]; break; }
            case StreamAccess::WriteOnly:     { fileHandle = [NSFileHandle fileHandleForWritingToURL: URL error: &error];   break; }
            case StreamAccess::ReadWrite:     { fileHandle = [NSFileHandle fileHandleForUpdatingURL: URL error: &error];    break; }
        }
        [URL release];

        if (const FileResult result = NSErrorToPathOperationResult(error); result != FileResult::Success)
            return result;

        // NOTE: From the tests I performed, no POSIX/fcntl/C-API buffering configuration results in any performance difference on Apple platforms, which is why no accounting for buffering is done here
        outFileStream = std::make_unique<FoundationFileStream>(fileHandle, openInfo);
        return FileResult::Success;
    }

    FileResult FoundationFileManager::EnumeratePaths(const Path& path, const PathEnumerationPredicate& Predicate) const
    {
        if (const FileResult result = FileManager::EnumeratePaths(path, Predicate); result != FileResult::Success)
            return result;

        if (!IsDirectory(path))
        {
            Predicate(path);
            return FileResult::Success;
        }

        std::filesystem::recursive_directory_iterator iterator(path);
        const std::filesystem::recursive_directory_iterator end;

        for (; iterator != end; ++iterator)
        {
            if (Predicate(iterator->path()))
            {
                iterator.disable_recursion_pending();
            }
        }

        return FileResult::Success;
    }

    /* --- GETTER METHODS --- */

    bool FoundationFileManager::IsFile(const Path& path) const
    {
        const std::string pathString = path;

        BOOL isDirectory = NO;
        return [fileManager fileExistsAtPath: [NSString stringWithCString: pathString.data() encoding: NSUTF8StringEncoding] isDirectory: &isDirectory] && !isDirectory;
    }

    bool FoundationFileManager::IsDirectory(const Path& path) const
    {
        const std::string pathString = path;

        BOOL isDirectory = NO;
        return [fileManager fileExistsAtPath: [NSString stringWithCString: pathString.data() encoding: NSUTF8StringEncoding] isDirectory: &isDirectory] && isDirectory;
    }

    FileResult FoundationFileManager::GetPathMetadata(const Path& path, PathMetadata& outMetadata) const
    {
        const NSURL* URL = PathToNSURL(path);

        NSError* error = nil;
        const NSDictionary<NSFileAttributeKey, id>* const attributes = [fileManager attributesOfItemAtPath: URL.path error: &error];

        if (const FileResult result = NSErrorToPathOperationResult(error); result != FileResult::Success)
        {
            [URL release];
            return result;
        }

        const NSDate* const dateCreated = [attributes objectForKey: NSFileCreationDate];
        const NSDate* const dateModified = [attributes objectForKey: NSFileModificationDate];

        const std::chrono::system_clock::time_point timeCreatedTimePoint(std::chrono::system_clock::time_point(std::chrono::seconds(static_cast<u64>(dateCreated.timeIntervalSince1970))));
        const std::chrono::system_clock::time_point timeModifiedTimePoint(std::chrono::system_clock::time_point(std::chrono::seconds(static_cast<u64>(dateModified.timeIntervalSince1970))));

        outMetadata =
        {
            .itemCount = 1,
            .memorySize = [[attributes objectForKey: NSFileSize] unsignedLongValue],
            .timeCreated = { timeCreatedTimePoint },
            .timeLastModified = { timeModifiedTimePoint }
        };

        if ([[attributes objectForKey: NSFileTypeDirectory] boolValue])
        {
            NSArray<NSString*>* contents = [fileManager contentsOfDirectoryAtPath: URL.path error: &error];
            if (contents != nil) outMetadata.itemCount = [contents count];
        }
        [URL release];

        return FileResult::Success;
    }

    Path FoundationFileManager::GetApplicationDirectoryPath() const
    {
        return { std::string_view(NSBundle.mainBundle.bundlePath.UTF8String, NSBundle.mainBundle.bundlePath.length) };
    }

    Path FoundationFileManager::GetExecutableDirectoryPath() const
    {
        return { std::string_view(NSBundle.mainBundle.executablePath.UTF8String, NSBundle.mainBundle.executablePath.length) };
    }

    Path FoundationFileManager::GetResourcesDirectoryPath() const
    {
        return { std::string_view(NSBundle.mainBundle.executablePath.UTF8String, NSBundle.mainBundle.resourcePath.length) };
    }

    Path FoundationFileManager::GetHomeDirectoryPath() const
    {
        return { std::string_view(NSHomeDirectory().UTF8String, NSHomeDirectory().length) };
    }

    Path FoundationFileManager::GetUserDirectoryPath() const
    {
        // NOTE: Only macOS has user folders
        #if SR_PLATFORM_macOS
            return { std::string_view(fileManager.homeDirectoryForCurrentUser.path.UTF8String, fileManager.homeDirectoryForCurrentUser.path.length) };
        #else
            return GetDocumentsDirectoryPath();
        #endif
    }

    Path FoundationFileManager::GetTemporaryDirectoryPath() const
    {
        return { std::string_view(NSTemporaryDirectory().UTF8String, NSTemporaryDirectory().length) };
    }

    Path FoundationFileManager::GetCachesDirectoryPath() const
    {
        NSURL* const URL = [fileManager URLForDirectory: NSCachesDirectory inDomain: NSUserDomainMask appropriateForURL: [NSURL fileURLWithPath: fileManager.currentDirectoryPath] create: YES error: nil];
        return { std::string_view(URL.path.UTF8String, URL.path.length) };
    }

    Path FoundationFileManager::GetDesktopDirectoryPath() const
    {
        NSURL* const URL = [fileManager URLForDirectory: NSDesktopDirectory inDomain: NSUserDomainMask appropriateForURL: [NSURL fileURLWithPath: fileManager.currentDirectoryPath] create: YES error: nil];
        return { std::string_view(URL.path.UTF8String, URL.path.length) };
    }

    Path FoundationFileManager::GetDownloadsDirectoryPath() const
    {
        NSURL* const URL = [fileManager URLForDirectory: NSDownloadsDirectory inDomain: NSUserDomainMask appropriateForURL: [NSURL fileURLWithPath: fileManager.currentDirectoryPath] create: YES error: nil];
        return { std::string_view(URL.path.UTF8String, URL.path.length) };
    }

    Path FoundationFileManager::GetDocumentsDirectoryPath() const
    {
        NSURL* const URL = [fileManager URLForDirectory: NSDocumentDirectory inDomain: NSUserDomainMask appropriateForURL: [NSURL fileURLWithPath: fileManager.currentDirectoryPath] create: YES error: nil];
        return { std::string_view(URL.path.UTF8String, URL.path.length) };
    }

    Path FoundationFileManager::GetPicturesDirectoryPath() const
    {
        NSURL* const URL = [fileManager URLForDirectory: NSPicturesDirectory inDomain: NSUserDomainMask appropriateForURL: [NSURL fileURLWithPath: fileManager.currentDirectoryPath] create: YES error: nil];
        return { std::string_view(URL.path.UTF8String, URL.path.length) };
    }

    Path FoundationFileManager::GetMusicDirectoryPath() const
    {
        NSURL* const URL = [fileManager URLForDirectory: NSMusicDirectory inDomain: NSUserDomainMask appropriateForURL: [NSURL fileURLWithPath: fileManager.currentDirectoryPath] create: YES error: nil];
        return { std::string_view(URL.path.UTF8String, URL.path.length) };
    }

    Path FoundationFileManager::GetVideosDirectoryPath() const
    {
        NSURL* const URL = [fileManager URLForDirectory: NSMoviesDirectory inDomain: NSUserDomainMask appropriateForURL: [NSURL fileURLWithPath: fileManager.currentDirectoryPath] create: YES error: nil];
        return { std::string_view(URL.path.UTF8String, URL.path.length) };
    }
}