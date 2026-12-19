//
// Created by Nikolay Kanchevski on 03.09.23.
//

#include "macOSContext.h"

#include <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include <mach/mach.h>
#include <sys/sysctl.h>

namespace Sierra
{

    namespace
    {
        NSArray<UTType*>* CreateAllowedContentTypes(const std::span<const std::string_view> allowedFileExtensions)
        {
            NSMutableArray<UTType*>* const contentTypes = [NSMutableArray<UTType*> arrayWithCapacity: allowedFileExtensions.size()];
            for (const std::string_view extension : allowedFileExtensions)
            {
                if (extension.size() <= 1) continue;

                const std::string_view extensionName = extension.substr(1);
                UTType* const contentType = [UTType typeWithFilenameExtension: [[[NSString alloc] initWithBytes: extensionName.data() length: extensionName.size() encoding: NSUTF8StringEncoding] autorelease]];
                if (contentType != nil) [contentTypes addObject: contentType];
            }

            return [contentTypes count] > 0 ? contentTypes : nil;
        }
    }

    /* --- CONSTRUCTORS --- */

    macOSContext::macOSContext()
        : windowManager({ }), fileManager({ .fileManager = [NSFileManager defaultManager] })
    {

    }

    /* --- POLLING METHODS --- */

    bool macOSContext::OpenAlertDialog(const AlertDialogOpenInfo& openInfo) const
    {
        NSAlert* const alert = [[NSAlert alloc] init];

        [alert setMessageText: [[[NSString alloc] initWithBytes: openInfo.title.data() length: openInfo.title.size() encoding: NSUTF8StringEncoding] autorelease]];
        if (!openInfo.message.empty()) [alert setInformativeText: [[[NSString alloc] initWithBytes: openInfo.message.data() length: openInfo.message.size() encoding: NSUTF8StringEncoding] autorelease]];

        [alert addButtonWithTitle: [[[NSString alloc] initWithBytes: openInfo.acceptButton.text.data() length: openInfo.acceptButton.text.size() encoding: NSUTF8StringEncoding] autorelease]];
        if (!openInfo.rejectButton.text.empty()) [alert addButtonWithTitle: [[[NSString alloc] initWithBytes: openInfo.rejectButton.text.data() length: openInfo.rejectButton.text.size() encoding: NSUTF8StringEncoding] autorelease]];

        switch (openInfo.severity)
        {
            case AlertSeverity::Info:
            case AlertSeverity::Question:   { [alert setAlertStyle: NSAlertStyleInformational]; break; }
            case AlertSeverity::Warning:    { [alert setAlertStyle: NSAlertStyleWarning]; break; }
            case AlertSeverity::Error:      { [alert setAlertStyle: NSAlertStyleCritical]; break; }
        }

        const bool accepted = [alert runModal] == NSAlertFirstButtonReturn;
        [alert release];

        return accepted;
    }

    std::vector<Path> macOSContext::OpenPathSelectionDialog(const PathSelectionDialogOpenInfo& openInfo) const
    {
        NSOpenPanel* const panel = [NSOpenPanel openPanel];

        if (openInfo.directoryPath != nullptr)
        {
            [panel setDirectoryURL: [NSURL fileURLWithPath: [NSString stringWithCString: openInfo.directoryPath->GetString().data() encoding: NSUTF8StringEncoding]]];
        }

        if (!openInfo.message.empty()) [panel setMessage: [[[NSString alloc] initWithBytes: openInfo.message.data() length: openInfo.message.size() encoding: NSUTF8StringEncoding] autorelease]];
        if (!openInfo.buttonText.empty()) [panel setPrompt: [[[NSString alloc] initWithBytes: openInfo.buttonText.data() length: openInfo.buttonText.size() encoding: NSUTF8StringEncoding] autorelease]];

        [panel setCanChooseFiles: openInfo.allowFiles];
        [panel setCanChooseDirectories: openInfo.allowDirectories];
        [panel setAllowsMultipleSelection: openInfo.allowMultiplePaths];

        if (NSArray<UTType*>* const allowedContentTypes = CreateAllowedContentTypes(openInfo.allowedFileExtensions))
        {
            [panel setAllowedContentTypes: allowedContentTypes];
        }

        std::vector<Path> filePaths = { };
        if ([panel runModal] == NSModalResponseOK)
        {
            filePaths.reserve(panel.URLs.count);
            for (NSURL* const URL in panel.URLs)
            {
                const NSString* const path = [URL.path stringByResolvingSymlinksInPath];
                filePaths.emplace_back(std::string(path.UTF8String));
            }
        }

        return filePaths;
    }

    std::optional<Path> macOSContext::OpenPathSaveDialog(const PathSaveDialogOpenInfo& openInfo) const
    {
        NSSavePanel* const panel = [NSSavePanel savePanel];

        if (openInfo.directoryPath != nullptr)
        {
            [panel setDirectoryURL: [NSURL fileURLWithPath: [NSString stringWithCString: openInfo.directoryPath->GetString().data() encoding: NSUTF8StringEncoding]]];
        }

        if (!openInfo.message.empty()) [panel setMessage: [[[NSString alloc] initWithBytes: openInfo.message.data() length: openInfo.message.size() encoding: NSUTF8StringEncoding] autorelease]];
        if (!openInfo.buttonText.empty()) [panel setPrompt: [[[NSString alloc] initWithBytes: openInfo.buttonText.data() length: openInfo.buttonText.size() encoding: NSUTF8StringEncoding] autorelease]];

        if (!openInfo.pathName.empty()) [panel setNameFieldStringValue: [[[NSString alloc] initWithBytes: openInfo.pathName.data() length: openInfo.pathName.size() encoding: NSUTF8StringEncoding] autorelease]];

        [panel setExtensionHidden: !openInfo.showExtension];
        [panel setAllowsOtherFileTypes: YES];
        [panel setAccessibilityExpanded: YES];

        if (NSArray<UTType*>* const allowedContentTypes = CreateAllowedContentTypes(openInfo.allowedFileExtensions))
        {
            [panel setAllowedContentTypes: allowedContentTypes];
        }

        if ([panel runModal] == NSModalResponseOK)
        {
            const NSString* const path = [panel.URL.path stringByResolvingSymlinksInPath];
            return Path(std::string(path.UTF8String));
        }

        return std::nullopt;
    }

    bool macOSContext::OpenPath(const Path& path) const
    {
        const std::string pathString = path;
        const bool result = [[NSWorkspace sharedWorkspace] openURL: [NSURL fileURLWithPath: [NSString stringWithCString: pathString.data() encoding: NSUTF8StringEncoding]]];
        return result;
    }

    /* --- GETTER METHODS --- */

    std::string macOSContext::GetUserName() const
    {
        const NSString* const userName = NSUserName();
        return userName != nil ? std::string(userName.UTF8String) : "Unknown User";
    }

    HostMemoryUsage macOSContext::GetMemoryUsage() const
    {
        HostMemoryUsage memoryUsage = { };

        // Read physical footprint of process, which is what system weighs it by when memory runs out
        task_vm_info_data_t taskInfo = { };
        mach_msg_type_number_t taskInfoCount = TASK_VM_INFO_COUNT;
        if (task_info(mach_task_self(), TASK_VM_INFO, reinterpret_cast<task_info_t>(&taskInfo), &taskInfoCount) == KERN_SUCCESS) memoryUsage.usedMemorySize = taskInfo.phys_footprint;

        // Apps are only terminated once RAM and swap run out, so process can grow by as many pages as can be reclaimed, and by remaining swap
        u64 availableMemorySize = 0;
        vm_statistics64_data_t memoryStatistics = { };
        mach_msg_type_number_t memoryStatisticsCount = HOST_VM_INFO64_COUNT;
        if (host_statistics64(mach_host_self(), HOST_VM_INFO64, reinterpret_cast<host_info64_t>(&memoryStatistics), &memoryStatisticsCount) == KERN_SUCCESS)
        {
            const u64 reclaimablePageCount = static_cast<u64>(memoryStatistics.free_count) + memoryStatistics.inactive_count + memoryStatistics.purgeable_count + memoryStatistics.speculative_count;
            availableMemorySize += reclaimablePageCount * vm_page_size;
        }

        // Swap grows on demand, so this is only how much its current files have left
        xsw_usage swapUsage = { };
        size_t swapUsageSize = sizeof(swapUsage);
        if (sysctlbyname("vm.swapusage", &swapUsage, &swapUsageSize, nullptr, 0) == 0) availableMemorySize += swapUsage.xsu_avail;

        memoryUsage.budgetMemorySize = memoryUsage.usedMemorySize + availableMemorySize;
        return memoryUsage;
    }

}
