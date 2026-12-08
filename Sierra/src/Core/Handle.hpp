//
// Created by Nikolay Kanchevski on 22.09.24.
//

#pragma once

#include "Base.h"

namespace Sierra
{

    /* --- CONCEPTS --- */
    template<typename T>
    concept HandleValueType = UnsignedType<T>;

    // Every handle type gets a tag of its own (an empty type, which is never defined, as only its name is ever used), so handles of different types can neither be compared, nor assigned to one another
    // NOTE: Declared like so: using TextureID = Sierra::Handle<uint64, struct TextureIDTag>;
    template<HandleValueType T, typename Tag>
    class Handle final
    {
    public:
        /* --- TYPE DEFINITIONS --- */
        using ValueType = T;

        /* --- CONSTRUCTORS --- */
        constexpr Handle() noexcept = default;

        // Raw values only turn into handles when asked to
        constexpr explicit Handle(const T givenValue) noexcept
            : value(givenValue)
        {

        }

        /* --- GETTER METHODS --- */
        [[nodiscard]] constexpr T GetValue() const noexcept { return value; }

        /* --- OPERATORS --- */
        [[nodiscard]] constexpr bool operator==(const Handle&) const noexcept = default;
        [[nodiscard]] constexpr auto operator<=>(const Handle&) const noexcept = default;

        /* --- COPY SEMANTICS --- */
        constexpr Handle(const Handle&) noexcept = default;
        constexpr Handle& operator=(const Handle&) noexcept = default;

        /* --- MOVE SEMANTICS --- */
        constexpr Handle(Handle&&) noexcept = default;
        constexpr Handle& operator=(Handle&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        constexpr ~Handle() noexcept = default;

    private:
        T value;

    };

    /* --- CONCEPTS --- */
    template<typename T>
    struct IsHandle : std::false_type { };

    template<HandleValueType T, typename Tag>
    struct IsHandle<Handle<T, Tag>> : std::true_type { };

    template<typename T>
    concept HandleType = IsHandle<T>::value;

}

// Lets handles key unordered containers, without a hasher being specified
template<Sierra::HandleValueType T, typename Tag>
struct std::hash<Sierra::Handle<T, Tag>>
{
    [[nodiscard]] std::size_t operator()(const Sierra::Handle<T, Tag> handle) const noexcept
    {
        return std::hash<T>()(handle.GetValue());
    }
};
