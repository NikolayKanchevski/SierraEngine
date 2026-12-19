//
// Created by Nikolay Kanchevski on 11.08.23.
//

#pragma once

#if defined(__cplusplus)
    #pragma region Standard Library
        #include <algorithm>
        #include <array>
        #include <atomic>
        #include <bit>
        #define _LIBCPP_HAS_NO_LOCALIZATION // For some reason <chrono> imports <format>, which is only supported as of iOS 16.3, so we use fmt instead
            #include <chrono>
        #undef _LIBCPP_HAS_NO_LOCALIZATION
        #include <compare>
        #include <concepts>
        #include <deque>
        #include <exception>
        #include <filesystem>
        #include <fstream>
        #include <functional>
        #include <future>
        #if defined(_WIN32)
            #define NOMINMAX
        #endif
        #include <limits>
        #include <mdspan>
        #include <memory>
        #include <mutex>
        #include <optional>
        #include <queue>
        #include <random>
        #include <regex>
        #include <source_location>
        #include <span>
        #include <string>
        #include <string_view>
        #include <thread>
        #include <type_traits>
        #include <unordered_map>
        #include <utility>
        #include <vector>
        #include <variant>
    #pragma endregion

    #pragma region External Libraries
        #include <fmt/format.h>
        #if SR_ENABLE_LOGGING
            #include <spdlog/spdlog.h>
        #endif

        #include <glm/glm.hpp>
        #include <glm/gtc/integer.hpp>
        #include <glm/gtc/type_ptr.hpp>
        #include <glm/gtx/quaternion.hpp>
        #include <glm/gtx/euler_angles.hpp>
        #include <glm/ext/matrix_transform.hpp>
        #include <glm/ext/matrix_clip_space.hpp>
        #include <glm/gtx/matrix_decompose.hpp>
    #pragma endregion
#endif
