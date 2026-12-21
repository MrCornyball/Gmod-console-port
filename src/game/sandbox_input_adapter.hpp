#pragma once

#include "sandbox_camera_controller.hpp"

namespace sandbox { namespace game {

struct RawSandboxButtons {
    bool menu_toggle=false, menu_up=false, menu_down=false;
    bool category_previous=false, category_next=false;
    bool subcategory_previous=false, subcategory_next=false;
    bool menu_confirm=false, menu_cancel=false, menu_favorite=false;
    bool menu_import=false;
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

    bool map(PlayerState& player, const RawSandboxInput& raw,
             float delta_seconds,
             SandboxFrameInput& out_input, SandboxCamera& out_camera);

private:
    SandboxCameraController& camera_;
    ControllerInputConfig config_;
};

} }
