//
// Created by Nikolay Kanchevski on 22.09.24.
//

#pragma once

#include "Path.h"
#include "../Utilities/Stream.h"

namespace Sierra
{

    enum class FileStreamBuffering : bool
    {
        Unbuffered,
        Buffered
    };

    struct FileStreamOpenInfo
    {
        const Path& filePath = { };
        StreamAccess access = StreamAccess::ReadWrite;
        FileStreamBuffering buffering = FileStreamBuffering::Unbuffered;
    };

    class SIERRA_API FileStream : public virtual Stream
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual const Path& GetFilePath() const = 0;

    protected:
        /* --- CONSTRUCTORS --- */
        explicit FileStream(const FileStreamOpenInfo& openInfo);

    };

}
