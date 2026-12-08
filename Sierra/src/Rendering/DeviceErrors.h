//
// Created by Nikolay Kanchevski on 4.10.24.
//

#pragma once

#include "../Core/Base.h"

namespace Sierra
{

    class SIERRA_API DeviceError : public std::runtime_error
    {
    protected:
        /* --- CONSTRUCTORS --- */
        DeviceError(std::string_view message, std::string_view error);

    };

    class SIERRA_API UnknownDeviceError final : public DeviceError
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit UnknownDeviceError(std::string_view message);

    };

    class SIERRA_API DeviceOutOfMemory : public DeviceError
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit DeviceOutOfMemory(std::string_view message);

    };

}