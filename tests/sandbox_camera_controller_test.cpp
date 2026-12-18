#include "../src/game/sandbox_camera_controller.hpp"

#include <cassert>
#include <cmath>
#include <limits>

using namespace sandbox::game;

int main() {
    PlayerState player;
    SandboxCameraController camera_controller;
    MappedControllerInput input;
    SandboxCamera camera;
    assert(camera_controller.update(player,input,camera));
    assert(std::fabs(camera.eye_position.z-(player.position.z+56.0f))<0.001f);
    assert(std::fabs(camera.forward.x-1.0f)<0.001f);

    input.yaw_delta=1.57079632679f;
    input.pitch_delta=0.5f;
    assert(camera_controller.update(player,input,camera));
    assert(std::fabs(player.yaw_radians-1.5707963f)<0.001f);
    assert(std::fabs(camera.forward.y-std::cos(0.5f))<0.001f);
    assert(std::fabs(camera.forward.z-std::sin(0.5f))<0.001f);
    assert(std::fabs(camera.forward.x)<0.001f);

    input.yaw_delta=10.0f;
    input.pitch_delta=10.0f;
    assert(camera_controller.update(player,input,camera));
    assert(camera_controller.pitch_radians()<=1.45f);
    assert(player.yaw_radians<=3.141593f && player.yaw_radians>=-3.141593f);

    const float old_yaw=player.yaw_radians;
    input.yaw_delta=std::numeric_limits<float>::quiet_NaN();
    assert(!camera_controller.update(player,input,camera));
    assert(player.yaw_radians==old_yaw);
    return 0;
}
