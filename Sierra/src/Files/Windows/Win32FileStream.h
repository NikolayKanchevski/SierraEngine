//
// Created by Nikolay Kanchevski on 16.10.24.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_WINDOWS
    #error "Including the Win32FileStream.h file is only allowed in Windows builds!"
#endif

#include "../FileStream.h"

namespace Sierra
{

    class SIERRA_API Win32FileStream final : public FileStream
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit Win32FileStream(void* fileHandle, const FileStreamOpenInfo& openInfo);

        /* --- POLLING METHODS --- */
        [[nodiscard]] StreamResult Read(std::span<u8> outMemory) override;
        [[nodiscard]] StreamResult Write(std::span<const u8> memory) override;

        /* --- SETTER METHODS --- */
        [[nodiscard]] StreamResult SetOffset(size offset) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] const Path& GetFilePath() const override { return filePath; }
        [[nodiscard]] size GetOffset() const override;
        [[nodiscard]] size GetSize() const override;
        [[nodiscard]] StreamAccess GetAccess() const override { return access; }

        // NOTE: Handle is a HANDLE, which is spelled out as void*, so that Windows.h does not have to be included here
        [[nodiscard]] void* GetFileHandle() const { return fileHandle; }

        /* --- DESTRUCTOR --- */
        ~Win32FileStream() override;

    private:
        void* fileHandle = nullptr;
        Path filePath = { };
        StreamAccess access = StreamAccess::ReadWrite;

    };

}
