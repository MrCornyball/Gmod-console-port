#include "sandbox_camera_controller.hpp"

#include <algorithm>
#include <cmath>

namespace sandbox { namespace game {

SandboxCameraController::SandboxCameraController(SandboxCameraConfig config)
    : config_(config) {}

bool SandboxCameraController::update(PlayerState& player,
                                     const MappedControllerInput& input,
                                     SandboxCamera& out_camera) {
    const float values[] = {player.position.x,player.position.y,player.position.z,
                            player.yaw_radians,input.yaw_delta,input.pitch_delta,
                            config_.eye_height,config_.max_pitch_radians,pitch_radians_};
    for (float value : values) if (!std::isfinite(value)) return false;
    if (config_.eye_height < 0.0f || config_.max_pitch_radians <= 0.0f ||
        config_.max_pitch_radians > 1.5707964f) return false;

    const float two_pi = 6.2831853071795864769f;
    float yaw = std::fmod(player.yaw_radians + input.yaw_delta + 3.14159265358979323846f,
                          two_pi);
    if (yaw < 0.0f) yaw += two_pi;
    yaw -= 3.14159265358979323846f;
    const float pitch = std::max(-config_.max_pitch_radians,
                                 std::min(config_.max_pitch_radians,
                                          pitch_radians_ + input.pitch_delta));
    const float cos_pitch = std::cos(pitch);
    SandboxCamera camera;
    camera.eye_position = {player.position.x,player.position.y,
                           player.position.z+config_.eye_height};
    camera.forward = {
        static_cast<float>(cos_pitch*std::cos(static_cast<double>(yaw))),
        static_cast<float>(cos_pitch*std::sin(static_cast<double>(yaw))),
        static_cast<float>(std::sin(static_cast<double>(pitch)))
    };
    if (!std::isfinite(camera.eye_position.z) ||
        !std::isfinite(camera.forward.x) || !std::isfinite(camera.forward.y) ||
        !std::isfinite(camera.forward.z)) return false;
    // Commit orientation only after all output values pass validation.
    player.yaw_radians = yaw;
    pitch_radians_ = pitch;
    out_camera = camera;
    return true;
}

} }
