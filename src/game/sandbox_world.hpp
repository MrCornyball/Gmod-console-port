#pragma once

#include "spawn_service.hpp"
#include "../engine/bsp/bsp_reader.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace sandbox { namespace game {

struct WorldEntity {
    SpawnedEntityHandle handle = 0;
    std::string model_path;
    SpawnVector3 position;
    SpawnVector3 velocity;
    SpawnVector3 angles;
    SpawnVector3 half_extents{8.0f, 8.0f, 8.0f};
    bool frozen = false;
};

class IPropCollision {
public:
    virtual ~IPropCollision() = default;
    virtual bool trace(const SpawnVector3& start, const SpawnVector3& end,
                       const SpawnVector3& half_extents, bsp::TraceResult& out) const = 0;
};

class BspPropCollision final : public IPropCollision {
public:
    explicit BspPropCollision(const bsp::Document& map) : map_(map) {}
    bool trace(const SpawnVector3& start, const SpawnVector3& end,
               const SpawnVector3& half_extents, bsp::TraceResult& out) const override;
private:
    const bsp::Document& map_;
};

class SandboxWorld final : public ISpawnWorld {
public:
    explicit SandboxWorld(const IPropCollision* collision = nullptr);

    bool spawn_model(const std::string& model_path, const SpawnVector3& position,
                     SpawnedEntityHandle& out_handle) override;
    bool remove_entity(SpawnedEntityHandle handle) override;

    const WorldEntity* find(SpawnedEntityHandle handle) const;
    WorldEntity* find_mutable(SpawnedEntityHandle handle);
    std::size_t entity_count() const { return entities_.size(); }
    const WorldEntity* entity_at(std::size_t index) const;
    bool raycast(const SpawnVector3& origin, const SpawnVector3& direction,
                 float max_distance, SpawnedEntityHandle& out_handle,
                 float* out_distance = nullptr) const;

    bool register_model_bounds(const std::string& model_path,
                               const SpawnVector3& mins,
                               const SpawnVector3& maxs);
    bool set_position(SpawnedEntityHandle handle, const SpawnVector3& position);
    bool set_angles(SpawnedEntityHandle handle, const SpawnVector3& angles);
    bool set_frozen(SpawnedEntityHandle handle, bool frozen);
    bool apply_impulse(SpawnedEntityHandle handle, const SpawnVector3& impulse);
    bool step(float delta_seconds, float gravity = 800.0f);

private:
    struct ModelBounds {
        std::string path;
        SpawnVector3 mins;
        SpawnVector3 maxs;
    };
    const IPropCollision* collision_;
    SpawnedEntityHandle next_handle_ = 1;
    std::vector<WorldEntity> entities_;
    std::vector<ModelBounds> model_bounds_;
};

} }
