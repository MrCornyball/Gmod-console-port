#pragma once

#include "physics_gun.hpp"

namespace sandbox { namespace game {

struct PhysicsGunInput {
    bool grab = false;
    bool freeze = false;
    bool remove = false;
    bool rotate_left = false;
    bool rotate_right = false;
    bool distance_in = false;
    bool distance_out = false;
};

struct PhysicsGunUpdate {
    bool acquired = false;
    bool released = false;
    bool frozen = false;
    bool removed = false;
    bool moved = false;
};

class PhysicsGunController {
public:
    explicit PhysicsGunController(PhysicsGun& gun) : gun_(gun) {}

    PhysicsGunUpdate update(const PhysicsGunInput& input,
                            const SpawnVector3& eye_position,
                            const SpawnVector3& forward,
                            float delta_seconds,
                            float trace_distance = 512.0f);

private:
    static bool rising_edge(bool down, bool& previous);
    PhysicsGun& gun_;
    bool previous_freeze_ = false;
    bool previous_remove_ = false;
    bool previous_rotate_left_ = false;
    bool previous_rotate_right_ = false;
    bool previous_distance_in_ = false;
    bool previous_distance_out_ = false;
    bool previous_grab_ = false;
};

} }
