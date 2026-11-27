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

// TODO decide if this is enough ir we need to put it under core it will be in a module?
// TODO think on the item above - do this for all the data folder members