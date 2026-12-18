#include "../src/game/sandbox_runtime.hpp"

#include <cassert>

using namespace sandbox::game;

class FakePad final : public IRawSandboxPad {
public:
    RawSandboxInput state;
    bool connected=true;
    bool poll(RawSandboxInput& out) override {
        if (!connected) return false;
        out=state;
        return true;
    }
};
class EmptyCollision final : public IPlayerCollision {
public:
    bool trace(const sandbox::bsp::Vec3&, const sandbox::bsp::Vec3& end,
               const sandbox::bsp::Vec3&, sandbox::bsp::TraceResult& out) const override {
        out=sandbox::bsp::TraceResult{};
        out.end_position=end;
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
    SandboxCameraController camera_controller;
    SandboxInputAdapter adapter(camera_controller);
    FakePad pad;
    SandboxRuntime runtime(pad,adapter,loop);
    PlayerState player;
    SandboxFrameResult result;
    SandboxCamera camera;

    pad.state.buttons.menu_toggle=true;
    assert(runtime.tick(player,1.0f/60.0f,result,camera));
    assert(menu.is_open() && result.menu.opened);
    pad.state.buttons.menu_toggle=false;
    assert(runtime.tick(player,1.0f/60.0f,result,camera));
    pad.state.buttons.menu_confirm=true;
    assert(runtime.tick(player,1.0f/60.0f,result,camera));
    assert(result.menu.spawn_succeeded && world.entity_count()==1);

    pad.state.buttons.menu_confirm=false;
    pad.state.buttons.menu_toggle=true;
    assert(runtime.tick(player,1.0f/60.0f,result,camera));
    assert(!menu.is_open());
    pad.state.buttons.menu_toggle=false;
    pad.state.buttons.physics_grab=true;
    assert(runtime.tick(player,1.0f/60.0f,result,camera));
    assert(result.physics_gun.acquired && gun.holding());

    pad.state.buttons.physics_grab=false;
    assert(runtime.tick(player,1.0f/60.0f,result,camera));
    assert(result.physics_gun.released && !gun.holding());

    pad.connected=false;
    assert(!runtime.tick(player,1.0f/60.0f,result,camera));
    return 0;
}
