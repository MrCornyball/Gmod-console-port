#include "ps4_sandbox_graphics.hpp"

namespace sandbox { namespace platform {

Ps4SandboxGraphics::~Ps4SandboxGraphics() { shutdown(); }

bool Ps4SandboxGraphics::initialize(const bsp::MapAsset& map,
                                    const char* vertex_shader_name,
                                    const char* fragment_shader_name,
                                    int width, int height) {
    if (ready() || !vertex_shader_name || !fragment_shader_name) return false;
    if (!context_.initialize(width, height)) {
        shutdown();
        return false;
    }
    if (!mesh_.upload(map.world_mesh)) {
        shutdown();
        return false;
    }
    if (!Ps4PrecompiledShaders::create_world_program(
            vertex_shader_name, fragment_shader_name, program_)) {
        shutdown();
        return false;
    }
    return true;
}

bool Ps4SandboxGraphics::render(const game::SandboxCamera& camera) {
    if (!ready()) return false;
    glViewport(0, 0, context_.width(), context_.height());
    glClearColor(0.12f, 0.16f, 0.21f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (glGetError() != GL_NO_ERROR) return false;

    Ps4WorldShader shader;
    shader.program = program_.program;
    shader.position_attribute = program_.position_attribute;
    shader.view_uniform = program_.view_uniform;
    shader.projection_uniform = program_.projection_uniform;
    shader.color_uniform = program_.color_uniform;

    Ps4WorldCamera world_camera;
    world_camera.eye[0] = camera.eye_position.x;
    world_camera.eye[1] = camera.eye_position.y;
    world_camera.eye[2] = camera.eye_position.z;
    world_camera.forward[0] = camera.forward.x;
    world_camera.forward[1] = camera.forward.y;
    world_camera.forward[2] = camera.forward.z;
    world_camera.up[0] = 0.0f;
    world_camera.up[1] = 0.0f;
    world_camera.up[2] = 1.0f;
    world_camera.aspect_ratio =
        static_cast<float>(context_.width()) / static_cast<float>(context_.height());

    const float world_color[4] = {0.68f, 0.72f, 0.78f, 1.0f};
    if (!renderer_.draw(mesh_, shader, world_camera, world_color)) return false;
    return context_.present();
}

void Ps4SandboxGraphics::shutdown() {
    if (context_.ready()) {
        Ps4PrecompiledShaders::destroy_world_program(program_);
        mesh_.destroy();
    } else {
        program_ = Ps4WorldPsslProgram{};
        mesh_.destroy();
    }
    context_.shutdown();
}

} } // namespace sandbox::platform
