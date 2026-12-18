#include "../src/game/sandbox_game_loop.hpp"

#include <cassert>

using namespace sandbox::game;

class EmptyCollision final : public IPlayerCollision {
public:
    bool trace(const sandbox::bsp::Vec3&, const sandbox::bsp::Vec3& end,
               const sandbox::bsp::Vec3&, sandbox::bsp::TraceResult& out) const override {
        out = sandbox::bsp::TraceResult{};
        out.end_position = end;
        return true;
    }
};

int main() {
    SandboxRegistry registry;
    SpawnableDefinition crate;
    crate.id="props.crate"; crate.name="Crate";
    crate.category=SpawnCategory::Props; crate.model_path="models/props/crate.mdl";
    assert(registry.add(crate));

    SandboxWorld world;
    SpawnService spawner(registry,world);
    SpawnMenuModel menu_model(registry);
    SpawnMenuController menu(menu_model,spawner);
    PhysicsGun gun(world);
    PhysicsGunController gun_controls(gun);
    PlayerController player_controller;
    EmptyCollision collision;
    SandboxGameLoop loop(player_controller,collision,world,menu,gun_controls);
    PlayerState player;
    SandboxCamera camera;
    camera.eye_position={0,0,64};
    camera.forward={1,0,0};
    SandboxFrameInput input;
    SandboxFrameResult result;

    input.spawn_menu.toggle=true;
    assert(loop.tick(player,input,camera,1.0f/60.0f,result));
    assert(menu.is_open() && result.menu.opened && result.simulation_steps==1);
    const float x_when_menu_open=player.position.x;

    input.spawn_menu.toggle=false;
    loop.tick(player,input,camera,1.0f/60.0f,result);
    input.movement.forward=1.0f;
    assert(loop.tick(player,input,camera,1.0f/60.0f,result));
    assert(player.position.x==x_when_menu_open); // menu suppresses movement

    input.spawn_menu={};
    input.spawn_menu.toggle=true;
    assert(loop.tick(player,input,camera,1.0f/60.0f,result));
    assert(!menu.is_open() && result.menu.closed);
    input.spawn_menu={};
    input.movement.forward=1.0f;
    assert(loop.tick(player,input,camera,1.0f/60.0f,result));
    assert(player.position.x>x_when_menu_open);

    input.movement={};
    input.spawn_menu.toggle=true;
    assert(loop.tick(player,input,camera,1.0f/60.0f,result));
    assert(menu.is_open());
    input.spawn_menu.toggle=false;
    loop.tick(player,input,camera,1.0f/60.0f,result);
    input.spawn_menu.confirm=true;
    assert(loop.tick(player,input,camera,1.0f/60.0f,result));
    assert(result.menu.spawn_succeeded && world.entity_count()==1);
    input.spawn_menu.confirm=false;
    loop.tick(player,input,camera,1.0f/60.0f,result);

    input.spawn_menu={};
    input.spawn_menu.toggle=true;
    assert(loop.tick(player,input,camera,1.0f/60.0f,result));
    assert(!menu.is_open());
    input.spawn_menu={};
    input.physics_gun.grab=true;
    assert(loop.tick(player,input,camera,1.0f/60.0f,result));
    assert(result.physics_gun.acquired && gun.holding());

    input.spawn_menu.toggle=true;
    assert(loop.tick(player,input,camera,1.0f/60.0f,result));
    assert(menu.is_open() && result.physics_gun.released && !gun.holding());

    assert(!loop.tick(player,input,camera,0.0f,result));
    assert(!loop.tick(player,input,camera,0.3f,result));
    return 0;
}
