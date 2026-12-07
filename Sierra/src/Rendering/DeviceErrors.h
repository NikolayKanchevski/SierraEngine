//
// Created by Nikolay Kanchevski on 4.10.24.
//

#pragma once

#include "../Core/Base.h"

namespace Sierra
{

    class SIERRA_API DeviceError : public std::runtime_error
    {
    public:
        /* --- COPY SEMANTICS --- */
        DeviceError(const DeviceError&) noexcept = default;
        DeviceError& operator=(const DeviceError&) noexcept = default;

        /* --- MOVE SEMANTICS --- */
        DeviceError(DeviceError&&) noexcept = default;
        DeviceError& operator=(DeviceError&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~DeviceError() noexcept override = default;

    protected:
        /* --- CONSTRUCTORS --- */
        DeviceError(std::string_view message, std::string_view error) noexcept;

    };

    class SIERRA_API UnknownDeviceError final : public DeviceError
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit UnknownDeviceError(std::string_view message) noexcept;

        /* --- COPY SEMANTICS --- */
        UnknownDeviceError(const UnknownDeviceError&) noexcept = default;
        UnknownDeviceError& operator=(const UnknownDeviceError&) noexcept = default;

        /* --- MOVE SEMANTICS --- */
        UnknownDeviceError(UnknownDeviceError&&) noexcept = default;
        UnknownDeviceError& operator=(UnknownDeviceError&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~UnknownDeviceError() noexcept override = default;
    };

    class SIERRA_API DeviceOutOfMemory : public DeviceError
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit DeviceOutOfMemory(std::string_view message) noexcept;

        /* --- COPY SEMANTICS --- */
        DeviceOutOfMemory(const DeviceOutOfMemory&) noexcept = default;
        DeviceOutOfMemory& operator=(const DeviceOutOfMemory&) noexcept = default;

        /* --- MOVE SEMANTICS --- */
        DeviceOutOfMemory(DeviceOutOfMemory&&) noexcept = default;
        DeviceOutOfMemory& operator=(DeviceOutOfMemory&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~DeviceOutOfMemory() noexcept override = default;
    };

}