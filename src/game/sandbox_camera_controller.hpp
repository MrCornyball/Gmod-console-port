#pragma once

#include "controller_input.hpp"
#include "sandbox_game_loop.hpp"

namespace sandbox { namespace game {

struct SandboxCameraConfig {
    float eye_height = 56.0f;
    float max_pitch_radians = 1.45f;
};

class SandboxCameraController {
public:
    explicit SandboxCameraController(SandboxCameraConfig config = SandboxCameraConfig{});
    bool update(const PlayerState& player, const MappedControllerInput& input,
                SandboxCamera& out_camera);
    float pitch_radians() const { return pitch_radians_; }

private:
    SandboxCameraConfig config_;
    float pitch_radians_ = 0.0f;
};

} }
