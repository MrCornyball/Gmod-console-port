#pragma once

#include "sandbox_world.hpp"

namespace sandbox { namespace game {

class PhysicsGun {
public:
    explicit PhysicsGun(SandboxWorld& world) : world_(world) {}

    bool grab_from_view(const SpawnVector3& eye_position, const SpawnVector3& forward,
                        float trace_distance, float hold_distance);
    bool grab(SpawnedEntityHandle handle, const SpawnVector3& eye_position,
              const SpawnVector3& forward, float distance);
    bool update(const SpawnVector3& eye_position, const SpawnVector3& forward);
    bool adjust_distance(float delta);
    bool rotate(const SpawnVector3& angle_delta);
    bool release(const SpawnVector3& throw_velocity = SpawnVector3{});
    bool freeze_target();
    bool remove_target();

    bool holding() const { return held_handle_ != 0; }
    SpawnedEntityHandle held_handle() const { return held_handle_; }
    float hold_distance() const { return hold_distance_; }

private:
    SandboxWorld& world_;
    SpawnedEntityHandle held_handle_ = 0;
    float hold_distance_ = 96.0f;
};

} }
