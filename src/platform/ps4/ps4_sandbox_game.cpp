#include "ps4_sandbox_game.hpp"

#include <utility>

namespace sandbox { namespace platform {

Ps4SandboxGame::Ps4SandboxGame(std::string content_root)
    : bootstrap_(std::move(content_root)) {}

Ps4SandboxGame::~Ps4SandboxGame() { stop(); }

bool Ps4SandboxGame::start(const std::string& map_path,
                           const char* vertex_shader_name,
                           const char* fragment_shader_name,
                           int width, int height, std::string* error) {
    if (started_ || !vertex_shader_name || !fragment_shader_name) return false;
    if (!bootstrap_.start_for_initial_user(map_path, error)) {
        stop();
        return false;
    }
    game::SandboxApplication* application = bootstrap_.application();
    const bsp::MapAsset* map = application ? application->map_asset() : nullptr;
    if (!map || !graphics_.initialize(*map, vertex_shader_name,
                                      fragment_shader_name, width, height)) {
        stop();
        return false;
    }
    started_ = true;
    return true;
}

bool Ps4SandboxGame::frame(float delta_seconds) {
    if (!ready()) return false;
    if (!bootstrap_.tick(delta_seconds, frame_result_, camera_)) return false;
    return graphics_.render(camera_);
}

void Ps4SandboxGame::stop() {
    started_ = false;
    graphics_.shutdown();
    bootstrap_.stop();
}

} } // namespace sandbox::platform
