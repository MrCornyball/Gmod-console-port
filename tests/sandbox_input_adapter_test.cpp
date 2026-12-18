#include "../src/game/sandbox_input_adapter.hpp"

#include <cassert>
#include <cmath>

using namespace sandbox::game;

int main() {
    PlayerState player;
    SandboxCameraController camera_controller;
    SandboxInputAdapter adapter(camera_controller);
    RawSandboxInput raw;
    SandboxFrameInput frame;
    SandboxCamera camera;

    raw.sticks.left_y=-1.0f;
    raw.sticks.right_x=0.5f;
    raw.sticks.jump=true;
    raw.buttons.menu_toggle=true;
    raw.buttons.menu_confirm=true;
    raw.buttons.physics_grab=true;
    assert(adapter.map(player,raw,1.0f/60.0f,player,frame,camera));
    assert(frame.movement.forward>0.9f && frame.movement.jump);
    assert(frame.spawn_menu.toggle && frame.spawn_menu.confirm);
    assert(frame.physics_gun.grab);
    assert(player.yaw_radians>0.0f);
    assert(camera.eye_position.z>player.position.z);
    assert(camera.forward.y>0.0f);

    const float yaw=player.yaw_radians;
    raw.sticks.right_x=0.0f;
    raw.sticks.right_y=0.0f;
    raw.sticks.left_y=0.0f;
    raw.buttons={};
    assert(adapter.map(player,raw,1.0f/60.0f,player,frame,camera));
    assert(frame.movement.forward==0.0f && !frame.movement.jump);
    assert(!frame.spawn_menu.toggle && !frame.physics_gun.grab);
    assert(std::fabs(player.yaw_radians-yaw)<0.001f);

    PlayerState other;
    assert(!adapter.map(player,raw,1.0f/60.0f,other,frame,camera));
    assert(!adapter.map(player,raw,0.0f,player,frame,camera));
    return 0;
}
