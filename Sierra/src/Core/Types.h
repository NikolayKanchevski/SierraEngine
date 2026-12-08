//
// Created by Nikolay Kanchevski on 9.10.24.
//

#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/integer.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/quaternion.hpp>
#include <glm/gtx/euler_angles.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/gtx/matrix_decompose.hpp>

#pragma region Concepts
    template<typename T>
    concept EnumType = std::is_enum_v<T>;

    template<typename T>
    concept NumericType = std::is_arithmetic_v<T>;

    template<typename T>
    concept UnsignedType = std::is_unsigned_v<T>;

    template<typename T>
    concept FloatingPointType = std::is_floating_point_v<T>;
#pragma endregion

#pragma region Types
    using i8 = int8_t;
    using i16 = int16_t;
    using i32 = int32_t;
    using i64 = int64_t;
    using u8 = uint8_t;
    using u16 = uint16_t;
    using u32 = uint32_t;
    using u64 = uint64_t;
    using f32 = float;
    using f64 = double;
    using size = size_t;

    template<size Length, NumericType Numeric>
    using Vector = glm::vec<Length, Numeric>;

    using f32x2 = Vector<2, f32>;
    using f32x3 = Vector<3, f32>;
    using f32x4 = Vector<4, f32>;
    using f64x2 = Vector<2, f64>;
    using f64x3 = Vector<3, f64>;
    using f64x4 = Vector<4, f64>;
    using i32x2 = Vector<2, i32>;
    using i32x3 = Vector<3, i32>;
    using i32x4 = Vector<4, i32>;
    using u32x2 = Vector<2, u32>;
    using u32x3 = Vector<3, u32>;
    using u32x4 = Vector<4, u32>;

    // Rows x columns like Slang, flipped for GLM
    template<size Rows, size Columns, NumericType Numeric>
    using Matrix = glm::mat<Columns, Rows, Numeric>;

    using f32x3x3 = Matrix<3, 3, f32>;
    using f32x4x4 = Matrix<4, 4, f32>;

    using quat = glm::qua<f32>;
#pragma endregion

#pragma region Math Concepts
    template<typename>
    struct IsVector : std::false_type { };

    template<size Length, NumericType Numeric>
    struct IsVector<Vector<Length, Numeric>> : std::true_type { };

    template<typename T>
    concept VectorType = IsVector<T>::value;
#pragma endregion