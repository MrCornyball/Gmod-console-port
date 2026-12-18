#include "../src/game/spawn_service.hpp"

#include <cassert>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

using namespace sandbox::game;

class FakeWorld : public ISpawnWorld {
public:
    bool fail_spawn = false;
    bool fail_remove = false;
    SpawnedEntityHandle next_handle = 1;
    std::vector<std::string> models;
    std::vector<SpawnVector3> positions;
    std::vector<SpawnedEntityHandle> removed;

    bool spawn_model(const std::string& path, const SpawnVector3& position,
                     SpawnedEntityHandle& out) override {
        if (fail_spawn) return false;
        models.push_back(path);
        positions.push_back(position);
        out = next_handle++;
        return true;
    }
    bool remove_entity(SpawnedEntityHandle handle) override {
        if (fail_remove) return false;
        removed.push_back(handle);
        return true;
    }
};

int main() {
    SandboxRegistry registry;
    SpawnableDefinition crate;
    crate.id = "props.crate";
    crate.name = "Crate";
    crate.category = SpawnCategory::Props;
    crate.model_path = "models/props/crate.mdl";
    crate.spawn_offset.z = 4.0f;
    assert(registry.add(crate));

    SpawnableDefinition tool;
    tool.id = "tool.physics";
    tool.name = "Physics Tool";
    tool.category = SpawnCategory::Tools;
    tool.model_path = "models/tools/physics.mdl";
    assert(registry.add(tool));

    SpawnableDefinition hidden = crate;
    hidden.id = "props.disabled";
    hidden.name = "Disabled";
    hidden.enabled = false;
    assert(registry.add(hidden));

    FakeWorld world;
    SpawnService service(registry, world);
    SpawnResult result;
    std::string error;
    assert(service.spawn("props.crate", {0, 0, 0}, {0, 0, 2}, 100, result, &error));
    assert(result.handle == 1);
    assert(std::fabs(result.position.x) < 0.001f);
    assert(std::fabs(result.position.z - 104.0f) < 0.001f);
    assert(world.models.size() == 1);
    assert(world.models[0] == "models/props/crate.mdl");
    assert(service.spawned_count() == 1);

    assert(!service.spawn("missing", {0,0,0}, {1,0,0}, 100, result));
    assert(!service.spawn("props.disabled", {0,0,0}, {1,0,0}, 100, result));
    assert(!service.spawn("tool.physics", {0,0,0}, {1,0,0}, 100, result));
    assert(!service.spawn("props.crate", {0,0,0}, {0,0,0}, 100, result));
    assert(!service.spawn("props.crate", {0,0,0}, {1,0,0}, 10, result));
    assert(!service.spawn("props.crate", {0,0,0}, {1,0,0}, 600, result));
    assert(!service.spawn("props.crate", {std::numeric_limits<float>::infinity(),0,0},
                          {1,0,0}, 100, result));
    world.fail_spawn = true;
    assert(!service.spawn("props.crate", {0,0,0}, {1,0,0}, 100, result));
    world.fail_spawn = false;

    assert(!service.remove(999));
    world.fail_remove = true;
    assert(!service.remove(result.handle));
    assert(service.spawned_count() == 1);
    world.fail_remove = false;
    assert(service.remove(result.handle));
    assert(service.spawned_count() == 0);
    assert(world.removed.size() == 1);
    return 0;
}
