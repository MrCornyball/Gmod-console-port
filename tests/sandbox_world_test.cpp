#include "../src/game/sandbox_world.hpp"

#include <cassert>
#include <cmath>
#include <limits>

using namespace sandbox::game;

class FloorCollision : public IPropCollision {
public:
    bool trace(const SpawnVector3&, const SpawnVector3& end,
               const SpawnVector3&, sandbox::bsp::TraceResult& out) const override {
        out = sandbox::bsp::TraceResult{};
        if (end.z < 8.0f) {
            out.hit = true;
            out.fraction = 0.5f;
            out.end_position = {end.x, end.y, 8.0f};
            out.normal = {0, 0, 1};
        } else {
            out.end_position = to_bsp_for_test(end);
        }
        return true;
    }
private:
    static sandbox::bsp::Vec3 to_bsp_for_test(const SpawnVector3& v) { return {v.x,v.y,v.z}; }
};

int main() {
    SandboxWorld world;
    SpawnedEntityHandle handle = 0;
    assert(world.spawn_model("models/props/crate.mdl", {0,0,64}, handle));
    assert(handle != 0 && world.entity_count() == 1);
    const WorldEntity* entity = world.find(handle);
    assert(entity && entity->position.z == 64.0f);
    assert(!world.spawn_model("../escape.mdl", {0,0,0}, handle));
    assert(!world.spawn_model("models/bad.mdl", {std::numeric_limits<float>::infinity(),0,0}, handle));
    assert(!world.set_position(handle, {0,0,std::numeric_limits<float>::quiet_NaN()}));
    assert(world.set_angles(handle, {0,90,0}));
    assert(world.set_frozen(handle, true));
    assert(!world.apply_impulse(handle, {0,0,100}));
    assert(world.step(1.0f/60.0f));
    assert(world.find(handle)->position.z == 64.0f);
    assert(world.set_frozen(handle, false));
    assert(world.apply_impulse(handle, {0,0,100}));
    const float before = world.find(handle)->position.z;
    assert(world.step(1.0f/60.0f));
    assert(world.find(handle)->position.z > before);
    assert(!world.step(0.1f));
    assert(!world.step(1.0f/60.0f, -1.0f));
    assert(world.remove_entity(handle));
    assert(world.entity_count() == 0 && !world.find(handle));

    SpawnedEntityHandle hit_handle = 0;
    float hit_distance = 0.0f;
    assert(world.spawn_model("models/props/target.mdl", {100,0,0}, hit_handle));
    assert(world.raycast({0,0,0}, {2,0,0}, 200, handle, &hit_distance));
    assert(handle == hit_handle);
    assert(std::fabs(hit_distance-92.0f)<0.001f);
    assert(!world.raycast({0,100,0}, {1,0,0}, 200, handle));
    assert(!world.raycast({0,0,0}, {0,0,0}, 200, handle));

    SandboxWorld builtins;
    SpawnedEntityHandle crate = 0, drum = 0, chair = 0;
    assert(builtins.spawn_model("models/props_junk/wood_crate001a.mdl", {0,0,0}, crate));
    assert(builtins.spawn_model("models/props_c17/oildrum001.mdl", {0,0,0}, drum));
    assert(builtins.spawn_model("models/props_c17/furniturechair001a.mdl", {0,0,0}, chair));
    assert(builtins.find(crate)->half_extents.x == 16.0f);
    assert(builtins.find(drum)->half_extents.z == 18.0f);
    assert(builtins.find(chair)->half_extents.z == 22.0f);

    SandboxWorld model_bounds_world;
    const std::string mdl_path = "models/props_junk/wood_crate001a.mdl";
    assert(model_bounds_world.register_model_bounds(mdl_path,
                                                     {-40,-12,-8}, {40,12,8}));
    assert(!model_bounds_world.register_model_bounds("../unsafe.mdl",
                                                      {-1,-1,-1}, {1,1,1}));
    assert(!model_bounds_world.register_model_bounds(mdl_path,
                                                      {2,0,0}, {1,1,1}));
    assert(model_bounds_world.spawn_model(mdl_path, {0,0,0}, handle));
    assert(model_bounds_world.find(handle)->half_extents.x == 40.0f);
    assert(model_bounds_world.find(handle)->half_extents.y == 12.0f);
    assert(model_bounds_world.find(handle)->half_extents.z == 8.0f);

    FloorCollision floor;
    SandboxWorld collision_world(&floor);
    assert(collision_world.spawn_model("models/props/barrel.mdl", {0,0,9}, handle));
    assert(collision_world.apply_impulse(handle, {0,0,-100}));
    assert(collision_world.step(1.0f/60.0f));
    assert(collision_world.find(handle)->position.z >= 8.0f);
    assert(collision_world.find(handle)->velocity.z == 0.0f);
    return 0;
}
