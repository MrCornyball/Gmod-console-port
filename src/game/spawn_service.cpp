#include "spawn_service.hpp"

#include <cmath>

namespace sandbox { namespace game {
namespace {

bool finite_vector(const SpawnVector3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}

} // namespace

SpawnService::SpawnService(const SandboxRegistry& registry, ISpawnWorld& world)
    : registry_(registry), world_(world) {}

bool SpawnService::spawn(const std::string& definition_id,
                         const SpawnVector3& eye_position,
                         const SpawnVector3& forward,
                         float distance,
                         SpawnResult& out,
                         std::string* error) {
    const SpawnableDefinition* definition = registry_.find(definition_id);
    if (!definition || !definition->enabled) {
        set_error(error, "spawnable definition is missing or disabled");
        return false;
    }
    if (definition->category != SpawnCategory::Props &&
        definition->category != SpawnCategory::NPCs &&
        definition->category != SpawnCategory::Weapons &&
        definition->category != SpawnCategory::Addons) {
        set_error(error, "this registered item is not a world-spawnable entity");
        return false;
    }
    if (definition->model_path.empty() || !is_safe_asset_path(definition->model_path)) {
        set_error(error, "spawnable definition has no safe model asset");
        return false;
    }
    if (!finite_vector(eye_position) || !finite_vector(forward) ||
        !std::isfinite(distance) || distance < 16.0f || distance > 512.0f) {
        set_error(error, "spawn transform or distance is invalid");
        return false;
    }
    const float length_sq = forward.x * forward.x + forward.y * forward.y +
                            forward.z * forward.z;
    if (!std::isfinite(length_sq) || length_sq < 0.0001f) {
        set_error(error, "forward direction must be non-zero");
        return false;
    }
    const float inverse_length = 1.0f / std::sqrt(length_sq);
    const SpawnVector3 direction = {forward.x * inverse_length,
                                    forward.y * inverse_length,
                                    forward.z * inverse_length};
    SpawnVector3 position = {
        eye_position.x + direction.x * distance + definition->spawn_offset.x,
        eye_position.y + direction.y * distance + definition->spawn_offset.y,
        eye_position.z + direction.z * distance + definition->spawn_offset.z
    };
    if (!finite_vector(position)) {
        set_error(error, "computed spawn position is not finite");
        return false;
    }

    SpawnedEntityHandle handle = 0;
    if (!world_.spawn_model(definition->model_path, position, handle) || handle == 0) {
        set_error(error, "world failed to create the entity");
        return false;
    }
    spawned_.push_back(handle);
    out.handle = handle;
    out.position = position;
    if (error) error->clear();
    return true;
}

bool SpawnService::remove(SpawnedEntityHandle handle) {
    for (std::vector<SpawnedEntityHandle>::iterator it = spawned_.begin();
         it != spawned_.end(); ++it) {
        if (*it != handle) continue;
        if (!world_.remove_entity(handle)) return false;
        spawned_.erase(it);
        return true;
    }
    return false;
}

} }
