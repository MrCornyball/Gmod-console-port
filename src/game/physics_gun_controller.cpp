#include "physics_gun_controller.hpp"

#include <cmath>

namespace sandbox { namespace game {

bool PhysicsGunController::rising_edge(bool down, bool& previous) {
    const bool pressed = down && !previous;
    previous = down;
    return pressed;
}

PhysicsGunUpdate PhysicsGunController::update(const PhysicsGunInput& input,
                                               const SpawnVector3& eye,
                                               const SpawnVector3& forward,
                                               float delta_seconds,
                                               float trace_distance) {
    PhysicsGunUpdate result;
    if (!std::isfinite(delta_seconds) || delta_seconds <= 0.0f ||
        delta_seconds > 0.1f) return result;

    const bool freeze = rising_edge(input.freeze, previous_freeze_);
    const bool remove = rising_edge(input.remove, previous_remove_);
    const bool rotate_left = rising_edge(input.rotate_left, previous_rotate_left_);
    const bool rotate_right = rising_edge(input.rotate_right, previous_rotate_right_);
    const bool distance_in = rising_edge(input.distance_in, previous_distance_in_);
    const bool distance_out = rising_edge(input.distance_out, previous_distance_out_);
    const bool grab_pressed = input.grab && !previous_grab_;
    const bool grab_released = !input.grab && previous_grab_;
    previous_grab_ = input.grab;

    if (remove && gun_.holding()) {
        result.removed = gun_.remove_target();
        return result;
    }
    if (freeze && gun_.holding()) {
        result.frozen = gun_.freeze_target();
        return result;
    }
    if (grab_pressed && !gun_.holding()) {
        result.acquired = gun_.grab_from_view(eye, forward, trace_distance, 96.0f);
    }
    if (gun_.holding() && input.grab) {
        if (distance_in) gun_.adjust_distance(-16.0f);
        if (distance_out) gun_.adjust_distance(16.0f);
        const float rotation = 15.0f;
        if (rotate_left) gun_.rotate({0.0f,-rotation,0.0f});
        if (rotate_right) gun_.rotate({0.0f,rotation,0.0f});
        result.moved = gun_.update(eye, forward);
    }
    if (gun_.holding() && grab_released) {
        result.released = gun_.release();
    }
    return result;
}

} }
