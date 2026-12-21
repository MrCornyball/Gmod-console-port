#include "sandbox_input_adapter.hpp"

namespace sandbox { namespace game {

SandboxInputAdapter::SandboxInputAdapter(SandboxCameraController& camera,
                                         ControllerInputConfig config)
    : camera_(camera), config_(config) {}

bool SandboxInputAdapter::map(PlayerState& player,
                              const RawSandboxInput& raw,
                              float delta_seconds,
                              SandboxFrameInput& out_input,
                              SandboxCamera& out_camera) {
    MappedControllerInput mapped;
    if (!map_controller_input(raw.sticks, config_, delta_seconds,
                              camera_.pitch_radians(), mapped)) return false;
    SandboxCamera camera;
    if (!camera_.update(player, mapped, camera)) return false;

    SandboxFrameInput frame;
    frame.movement = mapped.movement;
    frame.spawn_menu.toggle = raw.buttons.menu_toggle;
    frame.spawn_menu.up = raw.buttons.menu_up;
    frame.spawn_menu.down = raw.buttons.menu_down;
    frame.spawn_menu.previous_category = raw.buttons.category_previous;
    frame.spawn_menu.next_category = raw.buttons.category_next;
    frame.spawn_menu.previous_subcategory = raw.buttons.subcategory_previous;
    frame.spawn_menu.next_subcategory = raw.buttons.subcategory_next;
    frame.spawn_menu.confirm = raw.buttons.menu_confirm;
    frame.spawn_menu.cancel = raw.buttons.menu_cancel;
    frame.spawn_menu.favorite = raw.buttons.menu_favorite;
    frame.spawn_menu.import_local = raw.buttons.menu_import;
    frame.physics_gun.grab = raw.buttons.physics_grab;
    frame.physics_gun.freeze = raw.buttons.physics_freeze;
    frame.physics_gun.remove = raw.buttons.physics_remove;
    frame.physics_gun.rotate_left = raw.buttons.physics_rotate_left;
    frame.physics_gun.rotate_right = raw.buttons.physics_rotate_right;
    frame.physics_gun.distance_in = raw.buttons.physics_distance_in;
    frame.physics_gun.distance_out = raw.buttons.physics_distance_out;

    out_input = frame;
    out_camera = camera;
    return true;
}

} }
