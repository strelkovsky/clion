#pragma once

#include "graphics/opengl/vertex_array.hpp"
#include "graphics/opengl/texture.hpp"

class SpriteAtlas
{
public:
    auto init(std::string_view filename) -> void;
    auto bind() const -> void;

    graphics::opengl::Texture texture;
    graphics::opengl::VertexArray vao;
};
