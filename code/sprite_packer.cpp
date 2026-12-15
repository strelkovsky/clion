#include "sprite_packer.hpp"

#include "geometry_utils.hpp"
#include "resources.hpp"

#include "core/rgba.hpp"

#include "data/camera.hpp"

#include "graphics/opengl/commands.hpp"
#include "graphics/opengl/framebuffer.hpp"
#include "graphics/opengl/pipeline.hpp"
#include "graphics/opengl/vertex_array.hpp"

SpritePacker::SpritePacker(const std::string &folder, uint32_t width, uint32_t height) :
    _folder{folder}, _width{width}, _height{height}
{
}

auto SpritePacker::init() -> void
{
    _images = load_images(_folder);

    stbrp_context context;

    std::vector<stbrp_node> atlas_nodes(_width);

    stbrp_init_target(&context, static_cast<int32_t>(_width), static_cast<int32_t>(_height), atlas_nodes.data(), static_cast<int32_t>(atlas_nodes.size()));

    const auto rectangles_count = static_cast<int32_t>(_images.size());
    _rectangles.resize(rectangles_count);

    // transparent space arounf each sprite, so linear filtering does not bleed th neighbour sprites into it
    // each sprite is packed into a slot bigger with the padding and placed in its middle (1px on each size, 2px betweeb sprites)
    constexpr auto atlas_padding = 2;

    for (auto i = 0; i < _images.size(); ++i)
    {
        const auto& image_data = _images[i];

        _rectangles[i].w = image_data.width  + atlas_padding;
        _rectangles[i].h = image_data.height + atlas_padding;
    }

    const auto all_packed = stbrp_pack_rects(&context, _rectangles.data(), _images.size());
    printf("Packing status: %s\n\n", all_packed ? "All packed successfully!" : "Some rectangles did not fit.");

    for (auto& rectangle : _rectangles)
    {
        rectangle.x += atlas_padding / 2;
        rectangle.y += atlas_padding / 2;
        rectangle.w -= atlas_padding;
        rectangle.h -= atlas_padding;
    }

    std::ofstream output_file;
    output_file.open(std::string(_folder) + ".txt");

    // TODO maybe strip the "textures/" part from it
    output_file << _folder + "_atlas.png" << std::endl;

    output_file << rectangles_count << std::endl;

    // TODO check what whis ios::trunc does
    // TODO have the extension as sprites

    for (auto i = 0; i < _images.size(); ++i)
    {
        if (_rectangles[i].was_packed)
        {
            printf("Rect : Positioned at (%d, %d) [Size: %dx%d]\n", _rectangles[i].x, _rectangles[i].y, _rectangles[i].w, _rectangles[i].h);

            // TODO move this sprite atlas write into a separate function/class
            // TODO find a better/best way to write this in a file
            output_file << _rectangles[i].x << " " << _rectangles[i].y << " " << _rectangles[i].w << " " << _rectangles[i].h << " " << std::to_underlying(sprite_pivot::top_left) << std::endl;

            _geometry.append(create_sprite({ 0, 0,  static_cast<float>(_rectangles[i].w), static_cast<float>(_rectangles[i].h) }, false));
        }
        else
        {
            printf("Rect : FAILED to pack [Size: %dx%d]\n", _rectangles[i].w, _rectangles[i].h);
        }
    }
}

auto SpritePacker::build(const graphics::opengl::ShaderProgram& shader, const graphics::opengl::TextureSampler& sampler, const graphics::opengl::Buffer& camera_ubo, const graphics::opengl::Buffer& transform_ubo) -> void
{
    const auto channels = 4;
    const auto buffer_size = _width * _height * channels;

    // framebuffer - begin

    texture.type = GL_TEXTURE_2D;
    texture.create();
    texture.storage(_width, _height, GL_RGBA8, 1);

    //graphics::opengl::Renderbuffer renderbuffer;
    //renderbuffer.create();
    //renderbuffer.storage(atlas_width, atlas_height, GL_DEPTH_COMPONENT24);

    graphics::opengl::framebuffer framebuffer;
    framebuffer.create();
    framebuffer.bind(); // TODO в DSA вроде не нужно

    //glNamedFramebufferTexture(framebuffer, framebuffer_texture.handle, framebuffer_texture.handle, 0);
    // сюда отрисуется только ColorBit
    framebuffer.attach(texture,GL_COLOR_ATTACHMENT0, 0);
    // а сюда только DepthBit
    //framebuffer.attach(renderbuffer,GL_DEPTH_ATTACHMENT);

    // для работы буфера кадров нужно что-то к нему прикрепить,
    // он должен куда-то выводить изображение (какой-то контейнер, учакток памяти, чаще всего - текстуры).
    // а еще есть т.н. буфер рендеринга. Разница между ним и текстурой в том, что текстуру можно увидеть,
    // прикрепить к другому объекту, или сделать с ней что угодно. А буфер рендеринга - это то, чего вы не
    // видите, это просто часть буфера кадров. Допустим, буфер глубины может быть чем-то вроде буфера рендеринга.


    // framebuffer - end

    // pixel buffer object

    graphics::opengl::Buffer framebuffer_pbo;
    framebuffer_pbo.create();
    //glNamedBufferStorage(framebuffer_pbo.handle, atlas_width * atlas_height * 4, nullptr, GL_MAP_READ_BIT);
    framebuffer_pbo.storage(buffer_size, nullptr, GL_MAP_READ_BIT);
    framebuffer_pbo.bind(GL_PIXEL_PACK_BUFFER);

    // sprites

    graphics::opengl::Buffer sprites_vbo;
    sprites_vbo.create();
    sprites_vbo.storage(sizeof(sprite_vertex) * _geometry.vertices.size(), _geometry.vertices.data(), 0);

    graphics::opengl::Buffer sprites_ebo;
    sprites_ebo.create();
    sprites_ebo.storage(sizeof(uint32_t) * _geometry.elements.size(), _geometry.elements.data(), 0);

    graphics::opengl::VertexArray sprites_vao;
    sprites_vao.create();

    sprites_vao.attach_vertices(sprites_vbo, sizeof(sprite_vertex));
    sprites_vao.attach_elements(sprites_ebo);

    sprites_vao.attach_attribute({ 0, offsetof(sprite_vertex, position), 2, GL_FLOAT, 0 });
    sprites_vao.attach_attribute({ 1, offsetof(sprite_vertex, texcoord), 2, GL_FLOAT, 0 });

    const core::rgba framebuffer_color { 0.0f, 0.0f, 0.0f, 0.0f };

    graphics::opengl::Commands::clear(0.5f, 0.5f, 0.5f, 1.0f);

    graphics::opengl::Pipeline::disable(GL_MULTISAMPLE); // TODO check if this is really necesary for the atlas output
    //graphics::opengl::Pipeline::enable(GL_DEPTH_TEST);

    // atlas output begin

    framebuffer.clear(&framebuffer_color.r, 0);
    //framebuffer.clear(1.0f);
    framebuffer.bind();

    graphics::opengl::Commands::viewport(0, 0, _width, _height);
    // тут вызов не нужен, тк мы здесь рендерим в забинженный фреймбуффер, в котором уже установлены цвет и дептх.
    //graphics::opengl::Commands::clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // no blending: the spites do not overlap, so they are copied as they are
    // blending over the transparent clear color would multiply the rgb of the semi-transparent edges by alpha (dark edges in the png)
    graphics::opengl::Pipeline::disable(GL_BLEND);

    // rectangles

    data::camera sprite_camera_data;
    sprite_camera_data.view       = glm::mat4(1.0f);
    sprite_camera_data.projection = glm::ortho(0.0f, static_cast<float>(_width), static_cast<float>(_height), 0.0f, 0.0f, 1.0f);
    camera_ubo.subdata(0, sizeof(sprite_camera_data), &sprite_camera_data);

    shader.bind();
    sampler.bind(0);

    sprites_vao.bind();

    for (auto i = 0; i < _images.size(); ++i)
    {
        auto& rectangle = _rectangles[i];

        // TODO remove it if needed later on
        auto parent_matrix = glm::translate(glm::mat4(1.0f), { 0.0f, 0.0f, 0.0f });

        auto rectangle_matrix = glm::translate(parent_matrix, { rectangle.x, rectangle.y, 0.0f });
        transform_ubo.subdata(0, sizeof(glm::mat4), &rectangle_matrix);

        graphics::opengl::Texture rectangle_texture;
        rectangle_texture.type = GL_TEXTURE_2D;
        rectangle_texture.create();
        rectangle_texture.storage(rectangle.w, rectangle.h, GL_RGBA8, 1);
        rectangle_texture.subdata(rectangle.w, rectangle.h, GL_RGBA, 0, _images[i].pixels);
        rectangle_texture.bind(0);

        graphics::opengl::Commands::draw_elements(GL_TRIANGLES, i * 6, 6);

        rectangle_texture.destroy();
    }

    graphics::opengl::Commands::read_piexels(0, 0, _width, _height, GL_RGBA, GL_UNSIGNED_BYTE, buffer_size);

    if (const auto* pixels = static_cast<uint8_t*>(framebuffer_pbo.map(0, buffer_size, GL_MAP_READ_BIT)))
    {
        stbi_write_png((_folder +"_atlas.png").c_str(),
                   _width, _height, channels,
                   pixels + _width * channels * (_height - 1),
                   -_width * channels);

        framebuffer_pbo.unmap();
    }

    sprites_vao.destroy();
    sprites_vbo.destroy();
    sprites_ebo.destroy();
    framebuffer_pbo.destroy();
    framebuffer.destroy();

    for (const auto& image : _images)
    {
        stbi_image_free(image.pixels);
    }

    _images.clear();
}

// TODO remove the stbi_image_free from stbi_image and just use the default there, no custom allocator
