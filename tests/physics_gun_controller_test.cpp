#include "../src/game/physics_gun_controller.hpp"

#include <cassert>

using namespace sandbox::game;

int main() {
    SandboxWorld world;
    SpawnedEntityHandle handle=0;
    assert(world.spawn_model("models/props/crate.mdl",{100,0,0},handle));
    PhysicsGun gun(world);
    PhysicsGunController controls(gun);
    PhysicsGunInput input;
    auto update=controls.update(input,{0,0,0},{1,0,0},1.0f/60.0f);
    assert(!update.acquired && !gun.holding());

    input.grab=true;
    update=controls.update(input,{0,0,0},{1,0,0},1.0f/60.0f);
    assert(update.acquired && gun.holding());
    assert(world.find(handle)->position.x==96.0f);

    input.distance_out=true;
    input.rotate_right=true;
    update=controls.update(input,{0,0,0},{1,0,0},1.0f/60.0f);
    assert(update.moved);
    assert(gun.hold_distance()==112.0f);
    assert(world.find(handle)->angles.y==15.0f);
    // Holding controls does not repeat edge-triggered actions.
    update=controls.update(input,{0,0,0},{1,0,0},1.0f/60.0f);
    assert(gun.hold_distance()==112.0f);
    input.distance_out=false; input.rotate_right=false;
    controls.update(input,{0,0,0},{1,0,0},1.0f/60.0f);

    input.grab=false;
    update=controls.update(input,{0,0,0},{1,0,0},1.0f/60.0f);
    assert(update.released && !gun.holding());

    input.grab=true;
    update=controls.update(input,{0,0,0},{1,0,0},1.0f/60.0f);
    assert(update.acquired);
    input.freeze=true;
    update=controls.update(input,{0,0,0},{1,0,0},1.0f/60.0f);
    assert(update.frozen && world.find(handle)->frozen);
    input.freeze=false; input.grab=false;
    controls.update(input,{0,0,0},{1,0,0},1.0f/60.0f);
    assert(world.set_frozen(handle,false));

    input.grab=true;
    update=controls.update(input,{0,0,0},{1,0,0},1.0f/60.0f);
    assert(update.acquired);
    input.remove=true;
    update=controls.update(input,{0,0,0},{1,0,0},1.0f/60.0f);
    assert(update.removed && !world.find(handle));
    assert(!gun.holding());
    return 0;
}
