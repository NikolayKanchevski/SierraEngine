//
// Created by Nikolay Kanchevski on 4.12.26.
//

#pragma once

#pragma region Platform Detection
    #define SR_PLATFORM_WINDOWS 0
    #define SR_PLATFORM_LINUX 0
    #define SR_PLATFORM_macOS 0
    #define SR_PLATFORM_ANDROID 0
    #define SR_PLATFORM_iOS 0
    #define SR_PLATFORM_EMULATOR 0

    #if defined(_WIN32) || defined(_WIN64)
        #undef SR_PLATFORM_WINDOWS
        #define SR_PLATFORM_WINDOWS 1
    #elif defined(__APPLE__) || defined(__MACH__)
        #include "TargetConditionals.h"
        #if TARGET_OS_IOS
            #undef SR_PLATFORM_iOS
            #define SR_PLATFORM_iOS 1
        #elif TARGET_OS_OSX
            #undef SR_PLATFORM_macOS
            #define SR_PLATFORM_macOS 1
        #endif
        #if TARGET_OS_SIMULATOR
            #undef SR_PLATFORM_EMULATOR
            #define SR_PLATFORM_EMULATOR 1
        #endif
    #elif defined(__ANDROID__)
        #undef SR_PLATFORM_ANDROID
        #define SR_PLATFORM_ANDROID 1
    #elif defined(__linux__)
        #undef SR_PLATFORM_LINUX
        #define SR_PLATFORM_LINUX 1
    #endif
#pragma endregion

#pragma region Macros
    #define SR_VERSION_MAJOR 1
    #define SR_VERSION_MINOR 0
    #define SR_VERSION_PATCH 0

    #define SR_PLATFORM_DESKTOP (SR_PLATFORM_WINDOWS || SR_PLATFORM_LINUX || SR_PLATFORM_macOS)
    #define SR_PLATFORM_MOBILE (SR_PLATFORM_iOS || SR_PLATFORM_ANDROID)
    #define SR_PLATFORM_APPLE (SR_PLATFORM_macOS || SR_PLATFORM_iOS)

    #if !defined(SR_METAL_SUPPORTED)
        #define SR_METAL_SUPPORTED 0
    #endif
    #if !defined(SR_VULKAN_SUPPORTED)
        #define SR_VULKAN_SUPPORTED 0
    #endif
    #if !defined(SR_DIRECTX_SUPPORTED)
        #define SR_DIRECTX_SUPPORTED 0
    #endif
    #if !defined(SR_OPENGL_SUPPORTED)
        #define SR_OPENGL_SUPPORTED 0
    #endif
    #if !defined(SR_WEBGPU_SUPPORTED)
        #define SR_WEBGPU_SUPPORTED 0
    #endif

    #define SR_FORMAT(...) ::fmt::format(__VA_ARGS__)
    #define SR_DEFINE_ENUM_FLAG_OPERATORS(T)                                                                                                                  \
        inline constexpr std::underlying_type_t<T> operator&(const T left, const T right) { return std::to_underlying(left) & std::to_underlying(right); }    \
        inline constexpr bool operator<(const T left, const T right) { return std::to_underlying(left) < std::to_underlying(right); }                         \
        inline constexpr bool operator>(const T left, const T right) { return std::to_underlying(left) > std::to_underlying(right); }                         \
        inline constexpr bool operator>=(const T left, const T right) { return std::to_underlying(left) >= std::to_underlying(right); }                       \
        inline constexpr bool operator<=(const T left, const T right) { return std::to_underlying(left) <= std::to_underlying(right); }                       \
        inline constexpr T operator~(const T self) { return static_cast<T>(~std::to_underlying(self)); }                                                      \
        inline constexpr T operator^(const T left, const T right) { return static_cast<T>(std::to_underlying(left) ^ std::to_underlying(right)); }            \
        inline constexpr T operator|(const T left, const T right) { return static_cast<T>(std::to_underlying(left) | std::to_underlying(right)); }            \
        inline constexpr T& operator|=(T& left, const T right) { return left = left | right; }                                                                \
        inline constexpr T& operator&=(T& left, const T right) { return left = static_cast<T>(left & right); }                                                \
        inline constexpr T& operator^=(T& left, const T right) { return left = left ^ right; }

    #if SR_ENABLE_LOGGING
        #if defined(SR_LIBRARY_IMPLEMENTATION)
            #define SR_INFO(...) ::Sierra::Logger::GetCoreLogger().info(__VA_ARGS__)
            #define SR_WARNING(...) ::Sierra::Logger::GetCoreLogger().warn(__VA_ARGS__)
            #define SR_ERROR(...) ::Sierra::Logger::GetCoreLogger().error(__VA_ARGS__)
            #define SR_THROW(EXCEPTION) throw EXCEPTION

            #define SR_INFO_IF(EXPRESSION, ...) if (EXPRESSION) SR_INFO(__VA_ARGS__)
            #define SR_WARNING_IF(EXPRESSION, ...) if (EXPRESSION) SR_WARNING(__VA_ARGS__)
            #define SR_ERROR_IF(EXPRESSION, ...) if (EXPRESSION) SR_ERROR(__VA_ARGS__)

            #define SR_RETURN_IF(EXPRESSION, RESULT, ...) do { if (EXPRESSION) { SR_WARNING(__VA_ARGS__); return RESULT; } } while (0)
            #define SR_THROW_IF(EXPRESSION, EXCEPTION) if (EXPRESSION) SR_THROW(EXCEPTION)
        #else
            #define APP_INFO(...) ::Sierra::Logger::GetApplicationLogger().info(__VA_ARGS__)
            #define APP_WARNING(...) ::Sierra::Logger::GetApplicationLogger().warn(__VA_ARGS__)
            #define APP_ERROR(...) ::Sierra::Logger::GetApplicationLogger().error(__VA_ARGS__)
            #define APP_THROW(EXCEPTION) throw EXCEPTION

            #define APP_INFO_IF(EXPRESSION, ...) if (EXPRESSION) APP_INFO(__VA_ARGS__)
            #define APP_WARNING_IF(EXPRESSION, ...) if (EXPRESSION) APP_WARNING(__VA_ARGS__)
            #define APP_ERROR_IF(EXPRESSION, ...) if (EXPRESSION) APP_ERROR(__VA_ARGS__)

            #define APP_RETURN_IF(EXPRESSION, RESULT, ...) do { if (EXPRESSION) { APP_WARNING(__VA_ARGS__); return RESULT; } } while (0)
            #define APP_THROW_IF(EXPRESSION, EXCEPTION) if (EXPRESSION) APP_THROW(EXCEPTION)
        #endif

        #define _CONCAT_(x, y) x##y
        #define _CONCAT(x, y) _CONCAT_(x, y)
        #define SR_PROFILE_SCOPE() const ::Sierra::ScopeProfiler _CONCAT(_CONCAT(__PROFILER_LINE_, __LINE__), __)
    #else
        #if defined(SR_LIBRARY_IMPLEMENTATION)
            #define SR_INFO(...)
            #define SR_WARNING(...)
            #define SR_ERROR(...)
            #define SR_THROW(EXCEPTION)

            #define SR_INFO_IF(EXPRESSION, ...) static_cast<void>(EXPRESSION)
            #define SR_WARNING_IF(EXPRESSION, ...) static_cast<void>(EXPRESSION)
            #define SR_ERROR_IF(EXPRESSION, ...) static_cast<void>(EXPRESSION)
            #define SR_THROW_IF(EXPRESSION, EXCEPTION) static_cast<void>(EXPRESSION)
        #else
            #define APP_INFO(...)
            #define APP_WARNING(...)
            #define APP_ERROR(...)
            #define APP_THROW(EXCEPTION)

            #define APP_INFO_IF(EXPRESSION, ...) static_cast<void>(EXPRESSION)
            #define APP_WARNING_IF(EXPRESSION, ...) static_cast<void>(EXPRESSION)
            #define APP_ERROR_IF(EXPRESSION, ...) static_cast<void>(EXPRESSION)
            #define APP_THROW_IF(EXPRESSION, EXCEPTION) static_cast<void>(EXPRESSION)
        #endif
    #endif
#pragma endregion

#pragma region Core Headers
    #include "API.h"
    #include "Types.h"
    #include "Logger.h"
    #include "Errors.h"
    #include "../Utilities/ScopeProfiler.h"
#pragma endregion
