#include "sandbox_world.hpp"

#include <cmath>

namespace sandbox { namespace game {
namespace {

bool finite_vector(const SpawnVector3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

bsp::Vec3 to_bsp(const SpawnVector3& v) { return {v.x, v.y, v.z}; }
SpawnVector3 from_bsp(const bsp::Vec3& v) { return {v.x, v.y, v.z}; }

} // namespace

bool BspPropCollision::trace(const SpawnVector3& start, const SpawnVector3& end,
                             const SpawnVector3& half_extents,
                             bsp::TraceResult& out) const {
    return map_.trace_hull(to_bsp(start), to_bsp(end), to_bsp(half_extents), 1u, out);
}

SandboxWorld::SandboxWorld(const IPropCollision* collision) : collision_(collision) {}

bool SandboxWorld::spawn_model(const std::string& model_path,
                               const SpawnVector3& position,
                               SpawnedEntityHandle& out_handle) {
    if (!is_safe_asset_path(model_path) || !finite_vector(position) ||
        next_handle_ == 0) return false;
    WorldEntity entity;
    entity.handle = next_handle_++;
    entity.model_path = model_path;
    entity.position = position;
    entities_.push_back(entity);
    out_handle = entity.handle;
    return true;
}

bool SandboxWorld::remove_entity(SpawnedEntityHandle handle) {
    for (std::vector<WorldEntity>::iterator it = entities_.begin();
         it != entities_.end(); ++it) {
        if (it->handle != handle) continue;
        entities_.erase(it);
        return true;
    }
    return false;
}

const WorldEntity* SandboxWorld::find(SpawnedEntityHandle handle) const {
    for (const WorldEntity& entity : entities_)
        if (entity.handle == handle) return &entity;
    return nullptr;
}

WorldEntity* SandboxWorld::find_mutable(SpawnedEntityHandle handle) {
    for (WorldEntity& entity : entities_)
        if (entity.handle == handle) return &entity;
    return nullptr;
}

const WorldEntity* SandboxWorld::entity_at(std::size_t index) const {
    return index < entities_.size() ? &entities_[index] : nullptr;
}

bool SandboxWorld::set_position(SpawnedEntityHandle handle, const SpawnVector3& position) {
    WorldEntity* entity = find_mutable(handle);
    if (!entity || !finite_vector(position)) return false;
    entity->position = position;
    entity->velocity = {0, 0, 0};
    return true;
}

bool SandboxWorld::set_angles(SpawnedEntityHandle handle, const SpawnVector3& angles) {
    WorldEntity* entity = find_mutable(handle);
    if (!entity || !finite_vector(angles)) return false;
    entity->angles = angles;
    return true;
}

bool SandboxWorld::set_frozen(SpawnedEntityHandle handle, bool frozen) {
    WorldEntity* entity = find_mutable(handle);
    if (!entity) return false;
    entity->frozen = frozen;
    if (frozen) entity->velocity = {0, 0, 0};
    return true;
}

bool SandboxWorld::apply_impulse(SpawnedEntityHandle handle, const SpawnVector3& impulse) {
    WorldEntity* entity = find_mutable(handle);
    if (!entity || entity->frozen || !finite_vector(impulse)) return false;
    const SpawnVector3 velocity = {entity->velocity.x + impulse.x,
                                   entity->velocity.y + impulse.y,
                                   entity->velocity.z + impulse.z};
    if (!finite_vector(velocity)) return false;
    entity->velocity = velocity;
    return true;
}

bool SandboxWorld::step(float delta_seconds, float gravity) {
    if (!std::isfinite(delta_seconds) || delta_seconds <= 0.0f ||
        delta_seconds > 0.05f || !std::isfinite(gravity) || gravity < 0.0f)
        return false;
    for (WorldEntity& entity : entities_) {
        if (entity.frozen) continue;
        entity.velocity.z -= gravity * delta_seconds;
        SpawnVector3 target = {
            entity.position.x + entity.velocity.x * delta_seconds,
            entity.position.y + entity.velocity.y * delta_seconds,
            entity.position.z + entity.velocity.z * delta_seconds
        };
        if (!finite_vector(target) || !finite_vector(entity.velocity)) return false;
        if (!collision_) {
            entity.position = target;
            continue;
        }
        bsp::TraceResult trace;
        if (!collision_->trace(entity.position, target, entity.half_extents, trace))
            return false;
        if (trace.hit) {
            entity.position = from_bsp(trace.end_position);
            const float into_plane = entity.velocity.x * trace.normal.x +
                                     entity.velocity.y * trace.normal.y +
                                     entity.velocity.z * trace.normal.z;
            if (into_plane < 0.0f) {
                entity.velocity.x -= into_plane * trace.normal.x;
                entity.velocity.y -= into_plane * trace.normal.y;
                entity.velocity.z -= into_plane * trace.normal.z;
            }
        } else {
            entity.position = target;
        }
    }
    return true;
}

} }
