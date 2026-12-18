#include "ps4_sandbox_graphics.hpp"

#include <algorithm>
#include <cstdint>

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

bool Ps4SandboxGraphics::render(const game::SandboxCamera& camera,
                                const game::SandboxWorld& world) {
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

    // Until Source MDL/VTX/VVD material loading is implemented, spawned props
    // are rendered as simple solid box proxies. Their transforms come from the
    // same world entities used by collision and the physics gun.
    bsp::ModelMesh proxy_mesh;
    const std::size_t proxy_count = std::min<std::size_t>(world.entity_count(), 256);
    proxy_mesh.vertices.reserve(proxy_count * 8);
    proxy_mesh.indices.reserve(proxy_count * 36);
    for (std::size_t i = 0; i < proxy_count; ++i) {
        const game::WorldEntity* entity = world.entity_at(i);
        if (!entity) continue;
        const float x = std::max(0.5f, entity->half_extents.x);
        const float y = std::max(0.5f, entity->half_extents.y);
        const float z = std::max(0.5f, entity->half_extents.z);
        const std::uint32_t base = static_cast<std::uint32_t>(proxy_mesh.vertices.size());
        const float corners[8][3] = {
            {-x,-y,-z}, {x,-y,-z}, {x,y,-z}, {-x,y,-z},
            {-x,-y,z},  {x,-y,z},  {x,y,z},  {-x,y,z}
        };
        for (const auto& corner : corners) {
            proxy_mesh.vertices.push_back({entity->position.x + corner[0],
                                           entity->position.y + corner[1],
                                           entity->position.z + corner[2]});
        }
        const std::uint32_t box_indices[36] = {
            0,2,1, 0,3,2, 4,5,6, 4,6,7,
            0,1,5, 0,5,4, 1,2,6, 1,6,5,
            2,3,7, 2,7,6, 3,0,4, 3,4,7
        };
        for (std::uint32_t index : box_indices)
            proxy_mesh.indices.push_back(base + index);
    }
    if (!proxy_mesh.indices.empty()) {
        if (!prop_mesh_.upload(proxy_mesh, GL_DYNAMIC_DRAW)) return false;
        const float prop_color[4] = {0.78f, 0.58f, 0.30f, 1.0f};
        if (!renderer_.draw(prop_mesh_, shader, world_camera, prop_color)) return false;
    } else {
        prop_mesh_.destroy();
    }
    return context_.present();
}

void Ps4SandboxGraphics::shutdown() {
    if (context_.ready()) {
        Ps4PrecompiledShaders::destroy_world_program(program_);
        mesh_.destroy();
        prop_mesh_.destroy();
    } else {
        program_ = Ps4WorldPsslProgram{};
        mesh_.destroy();
        prop_mesh_.destroy();
    }
    context_.shutdown();
}

} } // namespace sandbox::platform
