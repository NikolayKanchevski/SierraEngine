//
// Created by Nikolay Kanchevski on 02.09.23.
//

#pragma once

#include "../Core/Base.h"

namespace Sierra
{

    /* --- CONCEPTS --- */
    template<typename T>
    concept RNGType = std::is_arithmetic_v<T>;

    class SIERRA_API RNG final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit RNG(u64 seed = static_cast<u64>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count())) noexcept;

        /* --- SETTER METHODS --- */
        void SetSeed(u64 seed) noexcept;

        /* --- GETTER METHODS --- */
        template<RNGType Type>
        [[nodiscard]] Type Random(const Type min = std::numeric_limits<Type>::min(), const Type max = std::numeric_limits<Type>::max())
        {
            if constexpr(std::is_same_v<Type, i16> || std::is_same_v<Type, i32> || std::is_same_v<Type, i64> || std::is_same_v<Type, u16> || std::is_same_v<Type, u32> || std::is_same_v<Type, u64>)
            {
                std::uniform_int_distribution<Type> distribution(min, max);
                return distribution(generator);
            }
            else if constexpr(std::is_same_v<Type, char> || std::is_same_v<Type, u8>)
            {
                return static_cast<char>(Random<i8>('!', '~'));
            }
            else if constexpr(std::is_same_v<Type, i8>)
            {
                return static_cast<i8>(Random<i16>(min, max));
            }
            else if constexpr(std::is_same_v<Type, u8>)
            {
                return static_cast<u8>(Random<i16>(min, max));
            }
            else if constexpr(std::is_same_v<Type, f32> || std::is_same_v<Type, f64>)
            {
                std::uniform_real_distribution<Type> distribution(min, max);
                return distribution(generator);
            }

            return { };
        }

        /* --- COPY SEMANTICS --- */
        RNG(const RNG&) noexcept = default;
        RNG& operator=(const RNG&) noexcept = default;

        /* --- MOVE SEMANTICS --- */
        RNG(RNG&&) noexcept = default;
        RNG& operator=(RNG&&) noexcept = default;
        
        /* --- DESTRUCTOR --- */
        ~RNG() noexcept = default;

    private:
        std::mt19937_64 generator;

    };

}
