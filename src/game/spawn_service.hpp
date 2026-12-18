#pragma once

#include "sandbox_registry.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace sandbox { namespace game {

struct SpawnVector3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

using SpawnedEntityHandle = std::uint64_t;

class ISpawnWorld {
public:
    virtual ~ISpawnWorld() = default;
    virtual bool spawn_model(const std::string& model_path,
                             const SpawnVector3& position,
                             SpawnedEntityHandle& out_handle) = 0;
    virtual bool remove_entity(SpawnedEntityHandle handle) = 0;
};

struct SpawnResult {
    SpawnedEntityHandle handle = 0;
    SpawnVector3 position;
};

class SpawnService {
public:
    explicit SpawnService(const SandboxRegistry& registry, ISpawnWorld& world);

    bool spawn(const std::string& definition_id,
               const SpawnVector3& eye_position,
               const SpawnVector3& forward,
               float distance,
               SpawnResult& out,
               std::string* error = nullptr);
    bool remove(SpawnedEntityHandle handle);
    std::size_t spawned_count() const { return spawned_.size(); }

private:
    const SandboxRegistry& registry_;
    ISpawnWorld& world_;
    std::vector<SpawnedEntityHandle> spawned_;
};

} }
