#include "sandbox_game_loop.hpp"

#include <cmath>

namespace sandbox { namespace game {

SandboxGameLoop::SandboxGameLoop(const PlayerController& player_controller,
                                 const IPlayerCollision& player_collision,
                                 SandboxWorld& world,
                                 SpawnMenuController& spawn_menu,
                                 PhysicsGunController& physics_gun)
    : player_controller_(player_controller), player_collision_(player_collision),
      world_(world), spawn_menu_(spawn_menu), physics_gun_(physics_gun) {}

bool SandboxGameLoop::tick(PlayerState& player, const SandboxFrameInput& input,
                           const SandboxCamera& camera, float frame_seconds,
                           SandboxFrameResult& result) {
    result = SandboxFrameResult{};
    if (!std::isfinite(frame_seconds) || frame_seconds <= 0.0f ||
        frame_seconds > 0.25f ||
        !std::isfinite(camera.eye_position.x) || !std::isfinite(camera.eye_position.y) ||
        !std::isfinite(camera.eye_position.z) || !std::isfinite(camera.forward.x) ||
        !std::isfinite(camera.forward.y) || !std::isfinite(camera.forward.z)) return false;

    result.menu = spawn_menu_.update(input.spawn_menu, camera.eye_position,
                                     camera.forward);
    PhysicsGunInput physics_input = input.physics_gun;
    if (spawn_menu_.is_open()) physics_input = PhysicsGunInput{};
    result.physics_gun = physics_gun_.update(physics_input,
                                             camera.eye_position,
                                             camera.forward,
                                             frame_seconds);

    accumulator_ += frame_seconds;
    if (!std::isfinite(accumulator_) || accumulator_ > 0.5f) return false;
    const float step = fixed_step_seconds();
    while (accumulator_ + 0.0000001f >= step) {
        PlayerInput movement = input.movement;
        if (spawn_menu_.is_open()) movement = PlayerInput{};
        if (!player_controller_.step(player, movement, player_collision_, step))
            return false;
        if (!world_.step(step)) return false;
        accumulator_ -= step;
        ++result.simulation_steps;
    }
    return true;
}

} }
