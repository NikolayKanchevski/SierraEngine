//
// Created by Nikolay Kanchevski on 30.09.24.
//

#pragma once

#include "API.h"
#include "Types.h"

namespace Sierra
{

    class SIERRA_API UnsupportedFeatureError final : public std::logic_error
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit UnsupportedFeatureError(std::string_view message);

    };

    class SIERRA_API UnexpectedTypeError final : public std::runtime_error
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit UnexpectedTypeError(std::string_view message);

    };

    class SIERRA_API InvalidValueError final : public std::runtime_error
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit InvalidValueError(std::string_view message);

    };

    class SIERRA_API InvalidConfigurationError final : public std::runtime_error
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit InvalidConfigurationError(std::string_view message);

    };

    class SIERRA_API InvalidOperationError final : public std::runtime_error
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit InvalidOperationError(std::string_view message);

    };

    class SIERRA_API UnexpectedSizeError final : public std::runtime_error
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit UnexpectedSizeError(const std::string_view message, const size actualSize, const size expectedSize);

    };

    class SIERRA_API ValueOutOfRangeError final : public std::out_of_range
    {
    public:
        /* --- CONSTRUCTORS --- */
        template<typename T> requires (std::is_arithmetic_v<T>)
        explicit ValueOutOfRangeError(const std::string_view message, const T value, const T minInclusive, const T maxInclusive)
            : std::out_of_range(SR_FORMAT("{0}! Error: Argument value [{1}] is outside valid range [{2}-{3}].", message, value, minInclusive, maxInclusive))
        {

        }

    };

    class SIERRA_API InvalidRangeError final : public std::range_error
    {
    public:
        /* --- CONSTRUCTORS --- */
        template<typename T> requires (std::is_arithmetic_v<T>)
        explicit InvalidRangeError(const std::string_view message, const T offset, const T size, const T minInclusive, const T maxInclusive)
            : std::range_error(SR_FORMAT("{0}! Error: Argument range [{1}-{2}] is outside valid range [{3}-{4}].", message, offset, offset + size, minInclusive, maxInclusive))
        {

        }

    };

}