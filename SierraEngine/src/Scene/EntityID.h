//
// Created by Nikolay Kanchevski on 25.09.24.
//

#pragma once

#include <entt/entt.hpp>

#include <Sierra/src/Core/Handle.hpp>

namespace SierraEngine
{
    using EntityID = Sierra::Handle<ENTT_ID_TYPE, struct EntityIDTag>;
}
