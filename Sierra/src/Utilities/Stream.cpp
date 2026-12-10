//
// Created by Nikolay Kanchevski on 24.12.24.
//

#include "Stream.h"

namespace Sierra
{

    /* --- POLLING METHODS --- */

    StreamResult Stream::Read(const std::span<u8> outMemory)
    {
        if (GetAccess() == StreamAccess::WriteOnly)
            return StreamResult::InvalidAccess;

        if (GetOffset() + outMemory.size() > GetSize())
            return StreamResult::InvalidRange;

        return StreamResult::Success;
    }

    StreamResult Stream::ReadToEnd(std::vector<u8>& outMemory)
    {
        outMemory.resize(GetSize() - GetOffset());
        return Read(outMemory);
    }

    StreamResult Stream::ReadAll(std::vector<u8>& outMemory)
    {
        if (const StreamResult result = SetOffset(0); result != StreamResult::Success)
            return result;

        outMemory.resize(GetSize());
        return Read(outMemory);
    }

    StreamResult Stream::Peek(const std::span<u8> outMemory)
    {
        if (const StreamResult result = Read(outMemory); result != StreamResult::Success)
            return result;

        if (const StreamResult result = SetOffset(GetOffset() - outMemory.size()); result != StreamResult::Success)
            return result;

        return StreamResult::Success;
    }

    StreamResult Stream::Write(const std::span<const u8>)
    {
        // NOTE: Unlike reads, writes are allowed to go past the end, as that is how streams grow
        if (GetAccess() == StreamAccess::ReadOnly)
            return StreamResult::InvalidAccess;

        return StreamResult::Success;
    }

    /* --- SETTER METHODS --- */

    StreamResult Stream::SetOffset(const size offset)
    {
        // NOTE: Offset is allowed to be at the very end, so that empty streams can be read from and appended to
        if (offset > GetSize())
            return StreamResult::InvalidOffset;

        return StreamResult::Success;
    }

    /* --- CONVERSIONS --- */

    std::string_view StreamResultToString(const StreamResult result)
    {
        switch (result)
        {
            case StreamResult::Unknown:          return "Unknown";
            case StreamResult::Success:          return "Success";
            case StreamResult::InvalidAccess:    return "Invalid access";
            case StreamResult::InvalidOffset:    return "Invalid offset";
            case StreamResult::InvalidRange:     return "Invalid range";
        }

        std::unreachable();
    }

}
