#pragma once

#include "sandbox_camera_controller.hpp"

namespace sandbox { namespace game {

struct RawSandboxButtons {
    bool menu_toggle=false, menu_up=false, menu_down=false;
    bool category_previous=false, category_next=false;
    bool menu_confirm=false, menu_cancel=false, menu_favorite=false;
    bool physics_grab=false, physics_freeze=false, physics_remove=false;
    bool physics_rotate_left=false, physics_rotate_right=false;
    bool physics_distance_in=false, physics_distance_out=false;
};

struct RawSandboxInput {
    RawControllerState sticks;
    RawSandboxButtons buttons;
};

class SandboxInputAdapter {
public:
    SandboxInputAdapter(SandboxCameraController& camera,
                        ControllerInputConfig config = ControllerInputConfig{});

    bool map(const PlayerState& player, const RawSandboxInput& raw,
             float delta_seconds, PlayerState& mutable_player,
             SandboxFrameInput& out_input, SandboxCamera& out_camera);

private:
    SandboxCameraController& camera_;
    ControllerInputConfig config_;
};

} }
