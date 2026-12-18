#pragma once

#include "physics_gun_controller.hpp"
#include "player_controller.hpp"
#include "spawn_menu_controller.hpp"

namespace sandbox { namespace game {

struct SandboxFrameInput {
    PlayerInput movement;
    SpawnMenuInput spawn_menu;
    PhysicsGunInput physics_gun;
};

struct SandboxCamera {
    SpawnVector3 eye_position;
    SpawnVector3 forward{1.0f,0.0f,0.0f};
};

struct SandboxFrameResult {
    SpawnMenuUpdate menu;
    PhysicsGunUpdate physics_gun;
    unsigned simulation_steps = 0;
};

class SandboxGameLoop {
public:
    SandboxGameLoop(const PlayerController& player_controller,
                    const IPlayerCollision& player_collision,
                    SandboxWorld& world,
                    SpawnMenuController& spawn_menu,
                    PhysicsGunController& physics_gun);

    bool tick(PlayerState& player, const SandboxFrameInput& input,
              const SandboxCamera& camera, float frame_seconds,
              SandboxFrameResult& result);

    static constexpr float fixed_step_seconds() { return 1.0f/60.0f; }

private:
    const PlayerController& player_controller_;
    const IPlayerCollision& player_collision_;
    SandboxWorld& world_;
    SpawnMenuController& spawn_menu_;
    PhysicsGunController& physics_gun_;
    float accumulator_ = 0.0f;
};

} }
