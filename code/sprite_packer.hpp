#pragma once

#include <stb_rect_pack.h>

#include "geometry.hpp"
#include "image_data.hpp"
#include "vertex_types.hpp"
#include "graphics/opengl/buffer.hpp"

#include "graphics/opengl/texture.hpp"
#include "graphics/opengl/shader_program.hpp"
#include "graphics/opengl/texture_sampler.hpp"

// TODO maybe call it SpriteAtlasPacker?
// TODO maybe at some point this can be extented from a tool class
class SpritePacker
{
public:
    SpritePacker(const std::string& folder, uint32_t width, uint32_t height);

    auto init() -> void; // TODO rename pack()
    auto build(const graphics::opengl::ShaderProgram& shader,
        const graphics::opengl::TextureSampler& sampler,
        const graphics::opengl::Buffer& camera_ubo,
        const graphics::opengl::Buffer& transform_ubo) -> void;

    graphics::opengl::Texture texture;

private:
    geometry<sprite_vertex, uint32_t> _geometry;

    std::vector<image_data> _images;
    std::vector<stbrp_rect> _rectangles;

    std::string _folder;

    uint32_t _width; // TODO are we using this?
    uint32_t _height; // TODO are we using this?
};

// TODO maybe the drawing can be in another class? like SpriteAtlasPackerDrawer? think of it

// TODO lets be sure always that width equals height - we always want square textures - better for performance
// TODO maybe if we can also have them as power of two? - hope I used the right terms
