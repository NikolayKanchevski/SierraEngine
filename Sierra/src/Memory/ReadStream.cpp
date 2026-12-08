//
// Created by Nikolay Kanchevski on 24.12.24.
//

#include "ReadStream.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    ReadStream::ReadStream(const std::span<const uint8> givenBuffer)
        : buffer(givenBuffer)
    {
        SR_THROW_IF(givenBuffer.data() == nullptr, InvalidValueError("Cannot create buffer read stream, as specified buffer must not be null"));
    }

    /* --- POLLING METHODS --- */

    StreamResult ReadStream::Read(std::span<uint8> outMemory)
    {
        if (const StreamResult result = Stream::Read(outMemory); result != StreamResult::Success)
            return result;

        std::memcpy(outMemory.data(), buffer.data() + offset, outMemory.size());
        offset += outMemory.size();

        return StreamResult::Success;
    }

    StreamResult ReadStream::Write(const std::span<const uint8>)
    {
        return StreamResult::InvalidAccess;
    }

    /* --- SETTER METHODS --- */

    StreamResult ReadStream::SetOffset(const size givenOffset)
    {
        if (const StreamResult result = Stream::SetOffset(givenOffset); result != StreamResult::Success)
            return result;

        offset = givenOffset;
        return StreamResult::Success;
    }

}