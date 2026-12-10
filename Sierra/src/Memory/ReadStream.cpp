//
// Created by Nikolay Kanchevski on 24.12.24.
//

#include "ReadStream.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    ReadStream::ReadStream(const std::span<const u8> givenBuffer)
        : buffer(givenBuffer)
    {

    }

    /* --- POLLING METHODS --- */

    StreamResult ReadStream::Read(std::span<u8> outMemory)
    {
        if (const StreamResult result = Stream::Read(outMemory); result != StreamResult::Success)
            return result;

        std::ranges::copy(buffer.subspan(offset, outMemory.size()), outMemory.begin());
        offset += outMemory.size();

        return StreamResult::Success;
    }

    StreamResult ReadStream::Write(const std::span<const u8>)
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