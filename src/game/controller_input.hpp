#pragma once
#include "player_controller.hpp"
namespace sandbox { namespace game {
struct RawControllerState { float left_x=0.0f,left_y=0.0f,right_x=0.0f,right_y=0.0f; bool jump=false; };
struct ControllerInputConfig { float move_deadzone=0.18f,look_deadzone=0.12f,look_sensitivity=2.5f,max_pitch_radians=1.45f; };
struct MappedControllerInput { PlayerInput movement; float yaw_delta=0.0f,pitch_delta=0.0f; };
bool map_controller_input(const RawControllerState&,const ControllerInputConfig&,float delta_seconds,float current_pitch_radians,MappedControllerInput&);
} }
