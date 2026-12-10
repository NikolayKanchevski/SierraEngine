//
// Created by Nikolay Kanchevski on 24.12.24.
//

#pragma once

#include "../Core/Base.h"

namespace Sierra
{

    enum class StreamAccess : u8
    {
        ReadOnly,
        WriteOnly,
        ReadWrite
    };

    enum class [[nodiscard]] StreamResult : u8
    {
        Unknown,
        Success,
        InvalidAccess,
        InvalidOffset,
        InvalidRange
    };

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API std::string_view StreamResultToString(StreamResult result);

    class SIERRA_API Stream
    {
    public:
        /* --- POLLING METHODS --- */
        virtual StreamResult Read(std::span<u8> outMemory);
        virtual StreamResult Write(std::span<const u8> memory);

        StreamResult ReadToEnd(std::vector<u8>& outMemory);
        StreamResult ReadAll(std::vector<u8>& outMemory);

        template<typename T> requires std::is_trivially_copyable_v<T>
        StreamResult ReadAs(T& outValue)
        {
            return Read({ reinterpret_cast<u8*>(&outValue), sizeof(T) });
        }

        StreamResult Peek(std::span<u8> outMemory);

        template<typename T> requires std::is_trivially_copyable_v<T>
        StreamResult PeekAs(T& outValue)
        {
            return Peek({ reinterpret_cast<u8*>(&outValue), sizeof(T) });
        }

        template<typename T> requires std::is_trivially_copyable_v<T>
        StreamResult WriteAs(const T& value)
        {
            return Write({ reinterpret_cast<const u8*>(&value), sizeof(T) });
        }

        /* --- SETTER METHODS --- */
        virtual StreamResult SetOffset(size offset);

        /* --- GETTER METHODS --- */
        [[nodiscard]] virtual size GetOffset() const = 0;
        [[nodiscard]] virtual size GetSize() const = 0;
        [[nodiscard]] virtual StreamAccess GetAccess() const = 0;

        /* --- COPY SEMANTICS --- */
        Stream(const Stream&) = delete;
        Stream& operator=(const Stream&) = delete;

        /* --- DESTRUCTOR --- */
        virtual ~Stream() = default;

    protected:
        /* --- CONSTRUCTORS --- */
        Stream() = default;

    };

}