//
// Created by Nikolay Kanchevski on 24.12.24.
//

#include "WriteStream.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    WriteStream::WriteStream(const size capacity)
    {
        buffer.reserve(capacity);
    }

    /* --- POLLING METHODS --- */

    StreamResult WriteStream::Read(std::span<u8> outMemory)
    {
        if (const StreamResult result = Stream::Read(outMemory); result != StreamResult::Success)
            return result;

        std::ranges::copy(std::span(buffer).subspan(offset, outMemory.size()), outMemory.begin());
        offset += outMemory.size();

        return StreamResult::Success;
    }

    StreamResult WriteStream::Write(const std::span<const u8> givenMemory)
    {
        if (const StreamResult result = Stream::Write(givenMemory); result != StreamResult::Success)
            return result;

        if (const size requiredMemorySize = offset + givenMemory.size(); requiredMemorySize >= buffer.size())
        {
            buffer.resize(requiredMemorySize);
        }

        std::ranges::copy(givenMemory, std::span(buffer).subspan(offset).begin());
        offset += givenMemory.size();

        return StreamResult::Success;
    }

    void WriteStream::Resize(const size memorySize)
    {
        buffer.resize(memorySize);
    }

    std::vector<u8> WriteStream::Release()
    {
        std::vector<u8> result = std::move(buffer);

        offset = 0;
        buffer = { };

        return result;
    }

    /* --- SETTER METHODS --- */

    StreamResult WriteStream::SetOffset(const size givenOffset)
    {
        if (const StreamResult result = Stream::SetOffset(givenOffset); result != StreamResult::Success)
            return result;

        offset = givenOffset;
        return StreamResult::Success;
    }

}