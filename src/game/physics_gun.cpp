#include "physics_gun.hpp"

#include <cmath>

namespace sandbox { namespace game {
namespace {

bool finite_vector(const SpawnVector3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

bool normalized(const SpawnVector3& v, SpawnVector3& out) {
    if (!finite_vector(v)) return false;
    const float length_sq = v.x*v.x + v.y*v.y + v.z*v.z;
    if (!std::isfinite(length_sq) || length_sq < 0.0001f) return false;
    const float inverse = 1.0f/std::sqrt(length_sq);
    out = {v.x*inverse,v.y*inverse,v.z*inverse};
    return true;
}

} // namespace

bool PhysicsGun::grab_from_view(const SpawnVector3& eye, const SpawnVector3& forward,
                                float trace_distance, float hold_distance) {
    SpawnedEntityHandle target = 0;
    if (!world_.raycast(eye, forward, trace_distance, target)) return false;
    return grab(target, eye, forward, hold_distance);
}

bool PhysicsGun::grab(SpawnedEntityHandle handle, const SpawnVector3& eye,
                      const SpawnVector3& forward, float distance) {
    SpawnVector3 direction;
    if (held_handle_ || !world_.find(handle) || !finite_vector(eye) ||
        !normalized(forward,direction) || !std::isfinite(distance) ||
        distance < 32.0f || distance > 512.0f) return false;
    held_handle_ = handle;
    hold_distance_ = distance;
    return update(eye,direction);
}

bool PhysicsGun::update(const SpawnVector3& eye, const SpawnVector3& forward) {
    SpawnVector3 direction;
    if (!held_handle_ || !finite_vector(eye) || !normalized(forward,direction) ||
        !world_.find(held_handle_)) return false;
    const SpawnVector3 target = {eye.x+direction.x*hold_distance_,
                                 eye.y+direction.y*hold_distance_,
                                 eye.z+direction.z*hold_distance_};
    return world_.set_position(held_handle_,target);
}

bool PhysicsGun::adjust_distance(float delta) {
    if (!held_handle_ || !std::isfinite(delta)) return false;
    const float next = hold_distance_ + delta;
    if (next < 32.0f || next > 512.0f) return false;
    hold_distance_ = next;
    return true;
}

bool PhysicsGun::rotate(const SpawnVector3& delta) {
    if (!held_handle_ || !finite_vector(delta)) return false;
    const WorldEntity* entity = world_.find(held_handle_);
    if (!entity) return false;
    const SpawnVector3 next = {entity->angles.x+delta.x,
                               entity->angles.y+delta.y,
                               entity->angles.z+delta.z};
    return world_.set_angles(held_handle_,next);
}

bool PhysicsGun::release(const SpawnVector3& throw_velocity) {
    if (!held_handle_ || !finite_vector(throw_velocity)) return false;
    const SpawnedEntityHandle handle = held_handle_;
    const WorldEntity* entity = world_.find(handle);
    if (!entity) {
        held_handle_ = 0;
        return false;
    }

    const bool has_throw = throw_velocity.x != 0.0f ||
                           throw_velocity.y != 0.0f ||
                           throw_velocity.z != 0.0f;
    if (entity->frozen && !has_throw) {
        held_handle_ = 0;
        return true;
    }

    const bool was_frozen = entity->frozen;
    if (was_frozen && !world_.set_frozen(handle,false)) return false;
    if (!world_.apply_impulse(handle,throw_velocity)) {
        if (was_frozen) world_.set_frozen(handle,true);
        return false;
    }
    held_handle_ = 0;
    return true;
}

bool PhysicsGun::freeze_target() {
    if (!held_handle_) return false;
    const SpawnedEntityHandle handle = held_handle_;
    held_handle_ = 0;
    return world_.set_frozen(handle,true);
}

bool PhysicsGun::remove_target() {
    if (!held_handle_) return false;
    const SpawnedEntityHandle handle = held_handle_;
    held_handle_ = 0;
    return world_.remove_entity(handle);
}

} }
