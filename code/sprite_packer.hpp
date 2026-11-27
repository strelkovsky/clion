#pragma once

#include <stb_rect_pack.h>

#include "geometry.hpp"
#include "texture_data.hpp"
#include "vertex_types.hpp"

// TODO maybe call it SpriteAtlasPacker?
// TODO maybe at some point this can be extented from a tool class
class SpritePacker
{
public:
    auto init(std::string_view folder, uint32_t width, uint32_t height) -> void;
    auto build() -> void;

    std::vector<texture_data> images_data;
    std::vector<stbrp_rect> rectangles;

    geometry<sprite_vertex, uint32_t> rectangles_geometry;

private:
    uint32_t _width;
    uint32_t _height;
};

// TODO maybe the drawing can be in another class? like SpriteAtlasPackerDrawer?
