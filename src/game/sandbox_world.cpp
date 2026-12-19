#include "sandbox_world.hpp"

#include <cmath>
#include <algorithm>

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
    // trace_hull returns false for a valid sweep with no contact. The
    // collision interface reports query success separately from out.hit.
    out = bsp::TraceResult{};
    out.end_position = to_bsp(end);
    map_.trace_hull(to_bsp(start), to_bsp(end), to_bsp(half_extents), 1u, out);
    return true;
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
    // Temporary collision/render bounds for the built-in Source prop set.
    // These are conservative approximations until MDL collision meshes load.
    if (model_path.find("wood_crate") != std::string::npos ||
        model_path.find("crate") != std::string::npos) {
        entity.half_extents = {16.0f, 16.0f, 16.0f};
    } else if (model_path.find("oildrum") != std::string::npos ||
               model_path.find("barrel") != std::string::npos) {
        entity.half_extents = {12.0f, 12.0f, 18.0f};
    } else if (model_path.find("chair") != std::string::npos) {
        entity.half_extents = {12.0f, 12.0f, 22.0f};
    }
    for (const ModelBounds& bounds : model_bounds_) {
        if (bounds.path != model_path) continue;
        entity.half_extents = {
            static_cast<float>(std::max(std::fabs(bounds.mins.x), std::fabs(bounds.maxs.x))),
            static_cast<float>(std::max(std::fabs(bounds.mins.y), std::fabs(bounds.maxs.y))),
            static_cast<float>(std::max(std::fabs(bounds.mins.z), std::fabs(bounds.maxs.z)))
        };
        break;
    }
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

bool SandboxWorld::raycast(const SpawnVector3& origin, const SpawnVector3& direction,
                           float max_distance, SpawnedEntityHandle& out_handle,
                           float* out_distance) const {
    if (!finite_vector(origin) || !finite_vector(direction) ||
        !std::isfinite(max_distance) || max_distance <= 0.0f) return false;
    const float length_sq = direction.x*direction.x + direction.y*direction.y + direction.z*direction.z;
    if (!std::isfinite(length_sq) || length_sq < 0.0001f) return false;
    const float inverse = 1.0f/std::sqrt(length_sq);
    const SpawnVector3 ray = {direction.x*inverse,direction.y*inverse,direction.z*inverse};
    float closest = max_distance;
    SpawnedEntityHandle closest_handle = 0;
    for (const WorldEntity& entity : entities_) {
        const SpawnVector3 mins = {entity.position.x-entity.half_extents.x,entity.position.y-entity.half_extents.y,entity.position.z-entity.half_extents.z};
        const SpawnVector3 maxs = {entity.position.x+entity.half_extents.x,entity.position.y+entity.half_extents.y,entity.position.z+entity.half_extents.z};
        float near_t=0.0f, far_t=closest;
        const float o[3]={origin.x,origin.y,origin.z}, d[3]={ray.x,ray.y,ray.z};
        const float lo[3]={mins.x,mins.y,mins.z}, hi[3]={maxs.x,maxs.y,maxs.z};
        bool hit=true;
        for(int axis=0;axis<3;++axis){
            if(std::fabs(d[axis])<0.000001f){if(o[axis]<lo[axis]||o[axis]>hi[axis]){hit=false;break;}continue;}
            float a=(lo[axis]-o[axis])/d[axis], b=(hi[axis]-o[axis])/d[axis];
            if(a>b){const float temp=a;a=b;b=temp;}
            if(a>near_t)near_t=a;
            if(b<far_t)far_t=b;
            if(near_t>far_t){hit=false;break;}
        }
        if(hit&&far_t>=0.0f&&near_t<=closest){closest=near_t;closest_handle=entity.handle;}
    }
    if(!closest_handle)return false;
    out_handle=closest_handle;
    if(out_distance)*out_distance=closest;
    return true;
}

bool SandboxWorld::register_model_bounds(const std::string& model_path,
                                         const SpawnVector3& mins,
                                         const SpawnVector3& maxs) {
    if (!is_safe_asset_path(model_path) || !finite_vector(mins) ||
        !finite_vector(maxs) || mins.x > maxs.x || mins.y > maxs.y ||
        mins.z > maxs.z || std::fabs(mins.x) > 1000000.0f ||
        std::fabs(mins.y) > 1000000.0f || std::fabs(mins.z) > 1000000.0f ||
        std::fabs(maxs.x) > 1000000.0f || std::fabs(maxs.y) > 1000000.0f ||
        std::fabs(maxs.z) > 1000000.0f) return false;
    for (ModelBounds& bounds : model_bounds_) {
        if (bounds.path != model_path) continue;
        bounds.mins = mins;
        bounds.maxs = maxs;
        return true;
    }
    model_bounds_.push_back({model_path, mins, maxs});
    return true;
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
