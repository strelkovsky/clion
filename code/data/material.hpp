#pragma once

#include "core/vec3.hpp"

namespace data
{
    struct alignas(16) material
    {
        core::vec3 albedo_color;
    };
}
