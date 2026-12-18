#pragma once

#include "ps4_sandbox_bootstrap.hpp"
#include "ps4_sandbox_graphics.hpp"

#include <string>

namespace sandbox { namespace platform {

// High-level lifecycle joining PS4 user/pad startup, map loading, graphics,
// gameplay ticking and presentation. The executable's main loop calls frame().
class Ps4SandboxGame {
public:
    explicit Ps4SandboxGame(std::string content_root = "/app0");
    ~Ps4SandboxGame();

    Ps4SandboxGame(const Ps4SandboxGame&) = delete;
    Ps4SandboxGame& operator=(const Ps4SandboxGame&) = delete;

    bool start(const std::string& map_path,
               const char* vertex_shader_name,
               const char* fragment_shader_name,
               int width = 1280, int height = 720,
               std::string* error = nullptr);
    bool frame(float delta_seconds);
    void stop();
    bool ready() const { return started_ && bootstrap_.ready() && graphics_.ready(); }

private:
    Ps4SandboxBootstrap bootstrap_;
    Ps4SandboxGraphics graphics_;
    game::SandboxFrameResult frame_result_;
    game::SandboxCamera camera_;
    bool started_ = false;
};

} } // namespace sandbox::platform
