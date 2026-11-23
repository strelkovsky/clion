#pragma once

#include "core/rgb.hpp"
#include "core/vec3.hpp"

namespace data
{
    struct alignas(16) light
    {
        core::rgb color;
        float intensity;

        core::vec3 source;
    };
}

