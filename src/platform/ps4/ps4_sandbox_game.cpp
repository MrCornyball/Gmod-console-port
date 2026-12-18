#include "ps4_sandbox_game.hpp"

#include <utility>

namespace sandbox { namespace platform {
namespace {
void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}
} // namespace


Ps4SandboxGame::Ps4SandboxGame(std::string content_root)
    : bootstrap_(std::move(content_root)) {}

Ps4SandboxGame::~Ps4SandboxGame() { stop(); }

bool Ps4SandboxGame::start(const std::string& map_path,
                           const char* vertex_shader_name,
                           const char* fragment_shader_name,
                           int width, int height, std::string* error) {
    if (started_) {
        set_error(error, "Sandbox game is already started.");
        return false;
    }
    if (!vertex_shader_name || !fragment_shader_name) {
        set_error(error, "World shader names must not be null.");
        return false;
    }
    if (error) error->clear();
    if (!bootstrap_.start_for_initial_user(map_path, error)) {
        if (error && error->empty())
            set_error(error, "PS4 user, controller, or BSP map startup failed.");
        stop();
        return false;
    }
    game::SandboxApplication* application = bootstrap_.application();
    const bsp::MapAsset* map = application ? application->map_asset() : nullptr;
    if (!map) {
        set_error(error, "BSP map was not available after application startup.");
        stop();
        return false;
    }
    if (!graphics_.initialize(*map, vertex_shader_name,
                              fragment_shader_name, width, height)) {
        set_error(error, "Piglet graphics or precompiled 3D world shader initialization failed.");
        stop();
        return false;
    }
    started_ = true;
    return true;
}

bool Ps4SandboxGame::frame(float delta_seconds) {
    if (!ready()) return false;
    if (!bootstrap_.tick(delta_seconds, frame_result_, camera_)) return false;
    game::SandboxApplication* application = bootstrap_.application();
    game::SandboxSession* session = application ? application->session() : nullptr;
    if (!session) return false;
    return graphics_.render(camera_, session->world());
}

void Ps4SandboxGame::stop() {
    started_ = false;
    graphics_.shutdown();
    bootstrap_.stop();
}

} } // namespace sandbox::platform
