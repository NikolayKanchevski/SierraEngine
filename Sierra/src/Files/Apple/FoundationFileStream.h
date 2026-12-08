//
// Created by Nikolay Kanchevski on 23.09.24.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_APPLE
    #error "Including the FoundationFileStream.h file is only allowed in Apple builds!"
#endif

#if defined(__OBJC__)
    #include <Foundation/Foundation.h>
#else
    namespace Sierra
    {
        using NSFileHandle = void;
    }
#endif

#include "../FileStream.h"

namespace Sierra
{

    class SIERRA_API FoundationFileStream final : public FileStream
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit FoundationFileStream(NSFileHandle* fileHandle, const FileStreamOpenInfo& openInfo);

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

        [[nodiscard]] const NSFileHandle* GetNSFileHandle() const { return fileHandle; }

        /* --- DESTRUCTOR --- */
        ~FoundationFileStream() override;

    private:
        NSFileHandle* fileHandle = nil;

        Path filePath = { };
        StreamAccess access = StreamAccess::ReadWrite;

    };

}