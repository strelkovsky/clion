#include "backends/glfw/window_factory.hpp"

#include "core/file.hpp"
#include "core/rgba.hpp"
#include "core/window_manager.hpp"
#include "core/physics.hpp"

#include "graphics/opengl/buffer.hpp"
#include "graphics/opengl/commands.hpp"
#include "graphics/opengl/framebuffer.hpp"
#include "graphics/opengl/pipeline.hpp"
#include "graphics/opengl/renderbuffer.hpp"
#include "graphics/opengl/shader_stage.hpp"
#include "graphics/opengl/shader_program.hpp"
#include "graphics/opengl/texture_sampler.hpp"
#include "graphics/opengl/texture.hpp"
#include "graphics/opengl/vertex_array.hpp"

#include "data/binding.hpp"
#include "data/camera.hpp"
#include "data/light.hpp"
#include "data/material.hpp"
#include "data/transform.hpp"

#include "camera.hpp"
#include "geometry.hpp"
#include "geometry_utils.hpp"
#include "resources.hpp"
#include "sprite.hpp"
#include "sprite_packer.hpp"
#include "sprite_renderer.hpp"
#include "text.hpp"

auto main() -> int32_t
{
    constexpr core::window::configuration window_configuration
    {
        "Hello World",1920, 1080, 4
    };

    const std::unique_ptr<core::base::WindowFactory> window_factory = std::make_unique<backends::glfw::WindowFactory>();

    core::WindowManager window_manager;
    window_manager.init(window_factory, window_configuration);

    const auto window = window_manager.window();
    const auto window_events = window_manager.window_events();

    static auto window_width = window_configuration.width;
    static auto window_height = window_configuration.height;

    static auto window_is_running = true;

    window_events->callbacks.on_resize = [&](uint32_t width, uint32_t height)
    {
        window_width = width;
        window_height = height;
    };

    window_events->callbacks.on_close = [&]
    {
        window_is_running = false;
    };

    gladLoadGL();

    graphics::opengl::ShaderStage model_vertex_stage;
    model_vertex_stage.create(GL_VERTEX_SHADER);
    model_vertex_stage.source(core::File::read("shaders/model_vert_shader.glsl"));

    graphics::opengl::ShaderStage model_fragment_stage;
    model_fragment_stage.create(GL_FRAGMENT_SHADER);
    model_fragment_stage.source(core::File::read("shaders/model_frag_shader.glsl"));

    graphics::opengl::ShaderStage sprite_vertex_stage;
    sprite_vertex_stage.create(GL_VERTEX_SHADER);
    sprite_vertex_stage.source(core::File::read("shaders/sprite_vert_shader.glsl"));

    graphics::opengl::ShaderStage sprite_fragment_stage;
    sprite_fragment_stage.create(GL_FRAGMENT_SHADER);
    sprite_fragment_stage.source(core::File::read("shaders/sprite_frag_shader.glsl"));

    graphics::opengl::ShaderStage basic_vertex_stage;
    basic_vertex_stage.create(GL_VERTEX_SHADER);
    basic_vertex_stage.source(core::File::read("shaders/basic_vert_shader.glsl"));

    graphics::opengl::ShaderStage basic_fragment_stage;
    basic_fragment_stage.create(GL_FRAGMENT_SHADER);
    basic_fragment_stage.source(core::File::read("shaders/basic_frag_shader.glsl"));

    graphics::opengl::ShaderStage text_vertex_stage;
    text_vertex_stage.create(GL_VERTEX_SHADER);
    text_vertex_stage.source(core::File::read("shaders/text_vert_shader.glsl"));

    graphics::opengl::ShaderStage text_fragment_stage;
    text_fragment_stage.create(GL_FRAGMENT_SHADER);
    text_fragment_stage.source(core::File::read("shaders/text_frag_shader.glsl"));

    graphics::opengl::ShaderProgram model_program_shader;
    model_program_shader.create();
    model_program_shader.attach(model_vertex_stage);
    model_program_shader.attach(model_fragment_stage);
    model_program_shader.link();

    graphics::opengl::ShaderProgram sprite_program_shader;
    sprite_program_shader.create();
    sprite_program_shader.attach(sprite_vertex_stage);
    sprite_program_shader.attach(sprite_fragment_stage);
    sprite_program_shader.link();

    graphics::opengl::ShaderProgram basic_program_shader;
    basic_program_shader.create();
    basic_program_shader.attach(basic_vertex_stage);
    basic_program_shader.attach(basic_fragment_stage);
    basic_program_shader.link();

    graphics::opengl::ShaderProgram text_program_shader;
    text_program_shader.create();
    text_program_shader.attach(text_vertex_stage);
    text_program_shader.attach(text_fragment_stage);
    text_program_shader.link();

    model_vertex_stage.destroy();
    model_fragment_stage.destroy();

    sprite_vertex_stage.destroy();
    sprite_fragment_stage.destroy();

    basic_vertex_stage.destroy();
    basic_fragment_stage.destroy();

    text_vertex_stage.destroy();
    text_fragment_stage.destroy();

    const auto [cube_geometry_vertices, cube_geometry_elements] = load_geometry("models/cube.obj");

    graphics::opengl::Buffer cube_geometry_vbo;
    cube_geometry_vbo.create();
    cube_geometry_vbo.storage(sizeof(model_vertex) * cube_geometry_vertices.size(), cube_geometry_vertices.data(), 0);

    graphics::opengl::Buffer cube_geometry_ebo;
    cube_geometry_ebo.create();
    cube_geometry_ebo.storage(sizeof(uint32_t) * cube_geometry_elements.size(), cube_geometry_elements.data(), 0);

    graphics::opengl::VertexArray cube_geometry_vao;
    cube_geometry_vao.create();

    cube_geometry_vao.attach_vertices(cube_geometry_vbo, sizeof(model_vertex));
    cube_geometry_vao.attach_elements(cube_geometry_ebo);

    cube_geometry_vao.attach_attribute({0, offsetof(model_vertex, position), 3, GL_FLOAT, 0});
    cube_geometry_vao.attach_attribute({1, offsetof(model_vertex, normal), 3, GL_FLOAT,  0});
    cube_geometry_vao.attach_attribute({2, offsetof(model_vertex, texcoord), 2, GL_FLOAT,  0});

    const auto [sphere_geometry_vertices, sphere_geometry_elements] = load_geometry("models/sphere.obj");

    graphics::opengl::Buffer sphere_geometry_vbo;
    sphere_geometry_vbo.create();
    sphere_geometry_vbo.storage(sizeof(model_vertex) * sphere_geometry_vertices.size(), sphere_geometry_vertices.data(), 0);

    graphics::opengl::Buffer sphere_geometry_ebo;
    sphere_geometry_ebo.create();
    sphere_geometry_ebo.storage(sizeof(uint32_t) * sphere_geometry_elements.size(), sphere_geometry_elements.data(), 0);

    graphics::opengl::VertexArray sphere_geometry_vao;
    sphere_geometry_vao.create();

    sphere_geometry_vao.attach_vertices(sphere_geometry_vbo, sizeof(model_vertex));
    sphere_geometry_vao.attach_elements(sphere_geometry_ebo);

    sphere_geometry_vao.attach_attribute({0, offsetof(model_vertex, position), 3, GL_FLOAT, 0});
    sphere_geometry_vao.attach_attribute({1, offsetof(model_vertex, normal), 3, GL_FLOAT,  0});
    sphere_geometry_vao.attach_attribute({2, offsetof(model_vertex, texcoord), 2, GL_FLOAT,  0});

    static data::camera model_camera_data;
    model_camera_data.view       = glm::lookAt(glm::vec3{ 0.0f, 0.0f, 10.0f }, glm::vec3{ 0.0f, 0.0f, 0.0f }, glm::vec3{ 0.0f, 1.0f, 0.0f });
    model_camera_data.projection = glm::perspective(glm::radians(45.0f), static_cast<float>(window_width) / static_cast<float>(window_height), 0.3f, 100.0f);

    data::camera sprite_camera_data;
    sprite_camera_data.view       = glm::mat4(1.0f);
    sprite_camera_data.projection = glm::ortho(0.0f, static_cast<float>(window_width), static_cast<float>(window_height), 0.0f, 0.0f, 1.0f);

    graphics::opengl::Buffer camera_ubo;
    camera_ubo.create();
    camera_ubo.bind(GL_UNIFORM_BUFFER, std::to_underlying(data::binding::camera));
    camera_ubo.storage(sizeof(model_camera_data), &model_camera_data, GL_DYNAMIC_STORAGE_BIT);

    glm::mat4 model_matrix {1.0f};
    glm::mat4 sprite_matrix {1.0f};

    graphics::opengl::Buffer transform_ubo;
    transform_ubo.create();
    transform_ubo.bind(GL_UNIFORM_BUFFER, std::to_underlying(data::binding::transform));
    transform_ubo.storage(sizeof(data::transform), &model_matrix, GL_DYNAMIC_STORAGE_BIT);

    graphics::opengl::Buffer material_ubo;
    material_ubo.create();
    material_ubo.bind(GL_UNIFORM_BUFFER, std::to_underlying(data::binding::material));
    material_ubo.storage(sizeof(data::material), nullptr, GL_DYNAMIC_STORAGE_BIT);

    data::light default_light
    {
        .color = { 1.0f, 0.5f, 0.31f },
        .intensity = 1.0f,
        .source = { -1.0f, -1.0f, -1.0f},
    };

    graphics::opengl::Buffer light_ubo;
    light_ubo.create();
    light_ubo.bind(GL_UNIFORM_BUFFER, std::to_underlying(data::binding::light));
    light_ubo.storage(sizeof(data::light), &default_light, GL_DYNAMIC_STORAGE_BIT);

    graphics::opengl::TextureSampler text_sampler;
    text_sampler.create();
    text_sampler.parameter(GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    text_sampler.parameter(GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    text_sampler.parameter(GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    text_sampler.parameter(GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    text_sampler.bind(0);

    // идея семплера - вам не нужно указывать для каждой текстуры какой фильтр использовать.
    graphics::opengl::TextureSampler model_sampler;
    model_sampler.create();
    model_sampler.parameter(GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    model_sampler.parameter(GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    model_sampler.bind(0);

    graphics::opengl::TextureSampler sprite_sampler;
    sprite_sampler.create();
    sprite_sampler.parameter(GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    sprite_sampler.parameter(GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    sprite_sampler.bind(0);

    image_data brick_image = load_image("textures/pavement_albedo.png");

    graphics::opengl::Texture brick_texture;
    brick_texture.type = GL_TEXTURE_2D;
    brick_texture.create();

    brick_texture.storage(brick_image.width, brick_image.height, GL_RGB8, 1);
    brick_texture.subdata(brick_image.width, brick_image.height, GL_RGB, 0, brick_image.pixels);

    // fonts - begin

    if (auto font_result = load_font("Antonio-Bold.ttf"); font_result != 0)
    {
        return font_result;
    }

    graphics::opengl::Buffer text_vbo;
    text_vbo.create();
    text_vbo.storage(1000 * sizeof(float), nullptr, GL_DYNAMIC_STORAGE_BIT); // TODO here the buffer is to big?

    // graphics::opengl::Buffer text_ebo;
    // text_ebo.create();
    // text_ebo.storage(1000 * sizeof(uint32_t), nullptr, GL_DYNAMIC_STORAGE_BIT);

    // TODO - pptimization | put all the characters inside the vertex buffer object

    graphics::opengl::VertexArray text_vao;
    text_vao.create();
    text_vao.attach_vertices(text_vbo, sizeof(text_vertex));

    text_vao.attach_attribute({ 0, offsetof(text_vertex,position), 2, GL_FLOAT, 0  });
    text_vao.attach_attribute({ 1, offsetof(text_vertex,texcoord), 2, GL_FLOAT, 0  });

    // fonts - end

    // atlas outpupt begin

    SpritePacker characters_packer {"textures/characters", 1024, 1024};
    characters_packer.init();
    characters_packer.build(sprite_program_shader, sprite_sampler, camera_ubo, transform_ubo);

    SpritePacker characters_faces_packer {"textures/characters_faces", 512, 512};
    characters_faces_packer.init();
    characters_faces_packer.build(sprite_program_shader, sprite_sampler, camera_ubo, transform_ubo);

    // atlas output end

    // sprite atlas reading - begin

    std::ifstream sprite_atlas_file {"textures/characters.txt"};

    std::string texture_filename;
    sprite_atlas_file >> texture_filename;

    auto sprite_atlas_image = load_image(texture_filename);

    uint32_t rectangles_count;
    sprite_atlas_file >> rectangles_count;

    std::vector<sprite> sprites;

    geometry<sprite_vertex, uint32_t> sprites_geometry;

    for (uint32_t i = 0; i < rectangles_count; i++)
    {
        sprite sprite;
        sprite_atlas_file >> sprite.x >> sprite.y >> sprite.w >> sprite.h;

        sprites.emplace_back(sprite);

        // TODO this can be made in another for loop after we are done with the reading? make sense?
        sprites_geometry.append(create_sprite({0, 0, sprite.w, sprite.h}, sprite.x, sprite.y, sprite.w, sprite.h, sprite_atlas_image.width, sprite_atlas_image.height, false));
    }

    graphics::opengl::Buffer sprites_vbo;
    sprites_vbo.create();
    sprites_vbo.storage(sizeof(sprite_vertex) * sprites_geometry.vertices.size(), sprites_geometry.vertices.data(), 0);

    graphics::opengl::Buffer sprites_ebo;
    sprites_ebo.create();
    sprites_ebo.storage(sizeof(uint32_t) * sprites_geometry.elements.size(), sprites_geometry.elements.data(), 0);

    graphics::opengl::VertexArray sprites_vao;
    sprites_vao.create();
    sprites_vao.attach_vertices(sprites_vbo, sizeof(sprite_vertex));
    sprites_vao.attach_elements(sprites_ebo);
    sprites_vao.attach_attribute({0, offsetof(sprite_vertex, position), 2, GL_FLOAT, 0});
    sprites_vao.attach_attribute({1, offsetof(sprite_vertex, texcoord), 2, GL_FLOAT,  0});

    graphics::opengl::Texture sprite_atlas_texture;
    sprite_atlas_texture.type = GL_TEXTURE_2D;
    sprite_atlas_texture.create();
    sprite_atlas_texture.storage(sprite_atlas_image.width, sprite_atlas_image.height, GL_RGBA8, 1);
    sprite_atlas_texture.subdata(sprite_atlas_image.width, sprite_atlas_image.height, GL_RGBA, 0, sprite_atlas_image.pixels);

    // sprite atlas reading - end

    // atlas viewer - begin

    const auto [atlas_viewer_vertices, atlas_viewer_elements] = create_sprite({0, 0, 256, 256}, true);

    graphics::opengl::Buffer atlas_viewer_geometry_vbo;
    atlas_viewer_geometry_vbo.create();
    atlas_viewer_geometry_vbo.storage(sizeof(sprite_vertex) * atlas_viewer_vertices.size(), atlas_viewer_vertices.data(), 0);

    graphics::opengl::Buffer atlas_viewer_geometry_ebo;
    atlas_viewer_geometry_ebo.create();
    atlas_viewer_geometry_ebo.storage(sizeof(uint32_t) * atlas_viewer_elements.size(), atlas_viewer_elements.data(), 0);

    graphics::opengl::VertexArray atlas_viewer_geometry_vao;
    atlas_viewer_geometry_vao.create();
    atlas_viewer_geometry_vao.attach_vertices(atlas_viewer_geometry_vbo, sizeof(sprite_vertex));
    atlas_viewer_geometry_vao.attach_elements(atlas_viewer_geometry_ebo);

    atlas_viewer_geometry_vao.attach_attribute({0, offsetof(sprite_vertex, position), 2, GL_FLOAT, 0});
    atlas_viewer_geometry_vao.attach_attribute({1, offsetof(sprite_vertex, texcoord), 2, GL_FLOAT,  0});

    // atlas viewer - end

    graphics::opengl::Pipeline::enable(GL_BLEND);
    graphics::opengl::Pipeline::blend(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    glm::vec3 red_color { 1.0f, 0.0f, 0.0f };
    glm::vec3 blue_color { 0.0f, 0.0f, 1.0f };

    glm::mat4 text_matrix {1.0f};

    auto default_texture_width = 1;
    auto default_texture_height = 1;

    uint8_t default_pixels[3] { 255, 255, 255 };

    graphics::opengl::Texture default_texture;
    default_texture.type = GL_TEXTURE_2D;
    default_texture.create();
    default_texture.storage(default_texture_width, default_texture_height, GL_RGB8, 1);
    default_texture.subdata(default_texture_width, default_texture_height, GL_RGB, 0, default_pixels);

    // physics

    static btCollisionShape* bt_cube_shape = new btBoxShape({ 1.0f, 1.0f, 1.0f });
    static btCollisionShape* bt_sphere_shape = new btSphereShape(1.0f);

    btTransform bt_object_transform;
    bt_object_transform.setIdentity();

    static auto bt_collision_object = new btCollisionObject();
    bt_collision_object->setCollisionShape(bt_cube_shape);
    bt_collision_object->setWorldTransform(bt_object_transform);

    static core::Physics physics;
    physics.init();

    physics.add_collision_object(bt_collision_object);

    constexpr  uint32_t debug_vertices_capacity = 10000;

    graphics::opengl::Buffer debug_vbo;
    debug_vbo.create();
    debug_vbo.storage(sizeof(editor_vertex) * debug_vertices_capacity, nullptr, GL_DYNAMIC_STORAGE_BIT);

    graphics::opengl::VertexArray debug_vao;
    debug_vao.create();
    debug_vao.attach_vertices(debug_vbo, sizeof(editor_vertex));
    debug_vao.attach_attribute({ 0, offsetof(editor_vertex,position), 3, GL_FLOAT, 0  });
    debug_vao.attach_attribute({ 1, offsetof(editor_vertex,color), 3, GL_FLOAT, 0  });

    // physics end

    // input begin

    static auto show_cube = true;
    static auto show_body = true;

    glfwSetKeyCallback(std::any_cast<GLFWwindow*>(window->handle()), [](GLFWwindow*, int32_t key, int32_t, int32_t action, int32_t)
    {
        if (key == GLFW_KEY_SPACE && action == GLFW_PRESS)
        {
            show_cube = !show_cube;
        }

        if (show_cube)
        {
            bt_collision_object->setCollisionShape(bt_cube_shape);
        }
        else
        {
            bt_collision_object->setCollisionShape(bt_sphere_shape);
        }

        if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        {
            window_is_running = false;
        }

        if (key == GLFW_KEY_TAB && action == GLFW_PRESS)
        {
            show_body = !show_body;
        }
    });

    glfwSetMouseButtonCallback(std::any_cast<GLFWwindow*>(window->handle()), [](GLFWwindow* glfw_window, int button, int action, int)
    {
        if (button == GLFW_MOUSE_BUTTON_1 && action == GLFW_PRESS)
        {
            double mouse_x;
            double mouse_y;

            glfwGetCursorPos(glfw_window, &mouse_x, &mouse_y);

            core::vec3 out_origin;
            core::vec3 out_direction;

            // glfw gives the cursor from the top-left corner, the function expects it from the bottom-left
            screen_pos_to_world_ray(
                static_cast<int>(mouse_x), window_height - static_cast<int>(mouse_y),
                window_width, window_height,model_camera_data.view,model_camera_data.projection,
                out_origin,out_direction);

            if (auto collision_object = physics.raycast(out_origin, out_direction))
            {
                std::println("hit");
            }
        }
    });

    // input end

    // у этого фреймбуффера будет handel = 0, что будет эквивалентно bind(0)
    graphics::opengl::framebuffer default_fb;
    default_fb.bind();

    while (window_is_running)
    {
        // update

        model_matrix = glm::rotate(glm::mat4(1.0f), static_cast<float>(glfwGetTime()), glm::vec3{ 0.0f, 1.0f, 0.0f } );
        sprite_matrix = glm::translate(glm::mat4(1.0f), { 10.0f, 10.0f, 0.0f } );

        // clearing

        graphics::opengl::Commands::clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        graphics::opengl::Commands::viewport(0, 0, window_width, window_height);

        // 3D drawing

        graphics::opengl::Pipeline::enable(GL_DEPTH_TEST);

        model_sampler.bind(0);

        // models

        model_camera_data.projection = glm::perspective(glm::radians(45.0f), static_cast<float>(window_width) / static_cast<float>(window_height), 0.3f, 100.0f);
        camera_ubo.subdata(0, sizeof(model_camera_data), &model_camera_data);

        transform_ubo.subdata(0, sizeof(model_matrix), &model_matrix);

        bt_object_transform.setFromOpenGLMatrix(&model_matrix[0].x);

        bt_collision_object->setWorldTransform(bt_object_transform);

        physics.update();

        // clamp to the buffer capacity so we never write past the end of debug_vbo
        const auto debug_vertices_count = std::min<size_t>(physics.debug()->vertices.size(), debug_vertices_capacity);

        debug_vbo.subdata(0, sizeof(core::vec3) * debug_vertices_count, physics.debug()->vertices.data());

        model_program_shader.bind();

        if (show_cube)
        {
            brick_texture.bind(0);

            cube_geometry_vao.bind();

            graphics::opengl::Commands::draw_elements(GL_TRIANGLES, 0, cube_geometry_elements.size());
        }
        else
        {
            default_texture.bind(0);

            sphere_geometry_vao.bind();

            graphics::opengl::Commands::draw_elements(GL_TRIANGLES, 0, sphere_geometry_elements.size());
        }

        basic_program_shader.bind();

        auto collider_matrix = glm::mat4{ 1.0f };
        transform_ubo.subdata(0, sizeof(collider_matrix), &collider_matrix);

        debug_vao.bind();

        graphics::opengl::Commands::draw_vertices(GL_LINES, 0, static_cast<int32_t>(debug_vertices_count));

        // 2D drawing

        graphics::opengl::Pipeline::disable(GL_DEPTH_TEST);

        // sprites

        sprite_sampler.bind(0);

        sprite_camera_data.projection = glm::ortho(0.0f, static_cast<float>(window_width), static_cast<float>(window_height), 0.0f, 0.0f, 1.0f);
        camera_ubo.subdata(0, sizeof(sprite_camera_data), &sprite_camera_data);

        sprite_program_shader.bind();

        // sprites drawing - begin

        uint32_t current_sprite_index = 4;

        sprite_atlas_texture.bind(0);
        sprites_vao.bind();

        render_sprite(1550.0f, 450.0f, 41, false,  transform_ubo);
        render_sprite(1495.0f, 536.0f, 44, false, transform_ubo);
        render_sprite(1765.0f, 536.0f, 44, true, transform_ubo);

        // sprites drawing - end

        // atlas viewer - begin

        if (show_body)
        {
            characters_packer.texture.bind(0);
        }
        else
        {
            characters_faces_packer.texture.bind(0);
        }

        transform_ubo.subdata(0, sizeof(sprite_matrix), &sprite_matrix);

        atlas_viewer_geometry_vao.bind();

        graphics::opengl::Commands::draw_elements(GL_TRIANGLES, 0, atlas_viewer_elements.size());

        // atlas viewer - end

        // texts

        text_sampler.bind(0);

        text_program_shader.bind();

        text_vao.bind();

        text_matrix = glm::translate(glm::mat4(1.0f), { 200.0f, 700.0f, 0.0f });
        transform_ubo.subdata(0, sizeof(text_matrix), &text_matrix);
        material_ubo.subdata(0, sizeof(glm::vec3), &red_color);
        render_text(text_vbo, "This is sample text");

        text_matrix = glm::translate(glm::mat4(1.0f), { 200.0f, 800.0f, 0.0f });
        text_matrix = glm::scale(text_matrix, { 0.5f, 0.5f, 0.5f });
        transform_ubo.subdata(0, sizeof(text_matrix), &text_matrix);
        material_ubo.subdata(0, sizeof(glm::vec3), &blue_color);
        render_text(text_vbo, "This is a second sample text");

        window_manager.update();
    }

    brick_texture.destroy();
    model_sampler.destroy();

    // TODO when we will have a resource/graphics manager maybe reuse these instead of delete? maybe it will save some time or something else

    cube_geometry_vao.destroy();
    atlas_viewer_geometry_vao.destroy();

    cube_geometry_vbo.destroy();
    cube_geometry_ebo.destroy();
    atlas_viewer_geometry_vbo.destroy();
    atlas_viewer_geometry_ebo.destroy();

    model_program_shader.destroy();
    sprite_program_shader.destroy();

    window->destroy();

    return 0;
}
