#include "../src/game/physics_gun.hpp"

#include <cassert>
#include <cmath>
#include <limits>

using namespace sandbox::game;

int main() {
    SandboxWorld world;
    SpawnedEntityHandle handle=0;
    assert(world.spawn_model("models/props/crate.mdl",{0,0,0},handle));
    PhysicsGun gun(world);
    assert(!gun.grab_from_view({0,100,0},{1,0,0},200,96));
    assert(gun.grab_from_view({0,0,0},{1,0,0},200,96));
    assert(gun.holding() && gun.held_handle()==handle);
    assert(gun.release());
    assert(!gun.grab(999,{0,0,0},{1,0,0},96));
    assert(!gun.grab(handle,{0,0,0},{0,0,0},96));
    assert(!gun.grab(handle,{0,0,0},{1,0,0},20));
    assert(gun.grab(handle,{0,0,0},{2,0,0},96));
    assert(gun.holding() && gun.held_handle()==handle);
    assert(std::fabs(world.find(handle)->position.x-96.0f)<0.001f);
    assert(!gun.grab(handle,{0,0,0},{1,0,0},96));
    assert(gun.adjust_distance(32));
    assert(gun.update({10,0,0},{1,0,0}));
    assert(std::fabs(world.find(handle)->position.x-138.0f)<0.001f);
    assert(!gun.adjust_distance(1000));
    assert(gun.rotate({0,45,0}));
    assert(std::fabs(world.find(handle)->angles.y-45.0f)<0.001f);
    assert(gun.release({0,0,100}));
    assert(!gun.holding());
    assert(std::fabs(world.find(handle)->velocity.z-100.0f)<0.001f);
    assert(!gun.release());

    assert(gun.grab(handle,{0,0,0},{1,0,0},64));
    assert(gun.freeze_target());
    assert(world.find(handle)->frozen);
    assert(!gun.holding());
    assert(!world.apply_impulse(handle,{0,0,10}));

    // A frozen prop can be grabbed and released without accidentally unfreezing.
    assert(gun.grab(handle,{0,0,0},{1,0,0},64));
    assert(gun.release());
    assert(world.find(handle)->frozen && !gun.holding());

    // Throwing a frozen prop explicitly unfreezes it and applies the impulse.
    assert(gun.grab(handle,{0,0,0},{1,0,0},64));
    assert(gun.release({0,0,25}));
    assert(!world.find(handle)->frozen);
    assert(std::fabs(world.find(handle)->velocity.z-25.0f)<0.001f);

    assert(gun.grab(handle,{0,0,0},{1,0,0},64));
    assert(gun.remove_target());
    assert(!world.find(handle));
    assert(!gun.holding());

    SpawnedEntityHandle second=0;
    assert(world.spawn_model("models/props/barrel.mdl",{0,0,0},second));
    assert(gun.grab(second,{0,0,0},{1,0,0},96));
    assert(!gun.release({std::numeric_limits<float>::infinity(),0,0}));
    return 0;
}
