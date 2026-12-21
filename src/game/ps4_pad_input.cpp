#include "ps4_pad_input.hpp"

#include <algorithm>

namespace sandbox { namespace game {

Ps4PadInput::~Ps4PadInput() { close(); }

bool Ps4PadInput::open(std::int32_t user_id) {
    if (handle_ >= 0) return true;
    if (scePadInit() != 0) return false;
    const std::int32_t handle = scePadOpen(user_id, ORBIS_PAD_PORT_TYPE_STANDARD, 0, nullptr);
    if (handle < 0) return false;
    handle_ = handle;
    return true;
}

void Ps4PadInput::close() {
    if (handle_ < 0) return;
    scePadClose(handle_);
    handle_ = -1;
}

float Ps4PadInput::stick_axis(std::uint8_t value) {
    const float centered = (static_cast<float>(value) - 128.0f) / 127.0f;
    return std::max(-1.0f, std::min(1.0f, centered));
}

bool Ps4PadInput::poll(RawSandboxInput& out) {
    if (handle_ < 0) return false;
    OrbisPadData data{};
    if (scePadRead(handle_, &data, 1) != 0 || !data.connected) {
        out = RawSandboxInput{};
        return false;
    }

    const std::uint32_t buttons = data.buttons;
    RawSandboxInput input;
    input.sticks.left_x = stick_axis(data.leftStick.x);
    input.sticks.left_y = stick_axis(data.leftStick.y);
    input.sticks.right_x = stick_axis(data.rightStick.x);
    input.sticks.right_y = stick_axis(data.rightStick.y);
    input.sticks.jump = (buttons & ORBIS_PAD_BUTTON_CROSS) != 0;

    input.buttons.menu_toggle = (buttons & ORBIS_PAD_BUTTON_OPTIONS) != 0;
    input.buttons.menu_up = (buttons & ORBIS_PAD_BUTTON_UP) != 0;
    input.buttons.menu_down = (buttons & ORBIS_PAD_BUTTON_DOWN) != 0;
    input.buttons.category_previous = (buttons & ORBIS_PAD_BUTTON_L1) != 0;
    input.buttons.category_next = (buttons & ORBIS_PAD_BUTTON_R1) != 0;
    input.buttons.subcategory_previous = (buttons & ORBIS_PAD_BUTTON_LEFT) != 0;
    input.buttons.subcategory_next = (buttons & ORBIS_PAD_BUTTON_RIGHT) != 0;
    input.buttons.menu_confirm = (buttons & ORBIS_PAD_BUTTON_CROSS) != 0;
    input.buttons.menu_cancel = (buttons & ORBIS_PAD_BUTTON_CIRCLE) != 0;
    input.buttons.menu_favorite = (buttons & ORBIS_PAD_BUTTON_TRIANGLE) != 0;
    input.buttons.menu_import = (buttons & ORBIS_PAD_BUTTON_SQUARE) != 0;

    input.buttons.physics_grab = data.analogButtons.r2 > 32;
    input.buttons.physics_freeze = (buttons & ORBIS_PAD_BUTTON_SQUARE) != 0;
    input.buttons.physics_remove = (buttons & ORBIS_PAD_BUTTON_TRIANGLE) != 0;
    input.buttons.physics_rotate_left = (buttons & ORBIS_PAD_BUTTON_LEFT) != 0;
    input.buttons.physics_rotate_right = (buttons & ORBIS_PAD_BUTTON_RIGHT) != 0;
    input.buttons.physics_distance_in = (buttons & ORBIS_PAD_BUTTON_L1) != 0;
    input.buttons.physics_distance_out = (buttons & ORBIS_PAD_BUTTON_R1) != 0;

    out = input;
    return true;
}

} }
