#include "controller_input.hpp"
#include <algorithm>
#include <cmath>
namespace sandbox { namespace game {
namespace {
bool finite(float v){return std::isfinite(v);}
bool map_stick(float x,float y,float deadzone,float& out_x,float& out_y){
 if(!finite(x)||!finite(y))return false;
 const float length=std::sqrt(x*x+y*y);
 if(length<=deadzone){out_x=0;out_y=0;return true;}
 const float magnitude=std::min(1.0f,(length-deadzone)/(1.0f-deadzone));
 const float scale=magnitude/length;out_x=x*scale;out_y=y*scale;return true;
}
}
bool map_controller_input(const RawControllerState&r,const ControllerInputConfig&c,float dt,float pitch,MappedControllerInput&out){
 if(!finite(r.left_x)||!finite(r.left_y)||!finite(r.right_x)||!finite(r.right_y)||!finite(c.move_deadzone)||!finite(c.look_deadzone)||!finite(c.look_sensitivity)||!finite(c.max_pitch_radians)||!finite(dt)||!finite(pitch)||dt<=0||dt>0.1f||c.move_deadzone<0||c.move_deadzone>=0.95f||c.look_deadzone<0||c.look_deadzone>=0.95f||c.look_sensitivity<0||c.max_pitch_radians<=0||c.max_pitch_radians>=1.5707964f||pitch < -c.max_pitch_radians||pitch > c.max_pitch_radians)return false;
 float mx,my,lx,ly;if(!map_stick(r.left_x,r.left_y,c.move_deadzone,mx,my)||!map_stick(r.right_x,r.right_y,c.look_deadzone,lx,ly))return false;
 MappedControllerInput mapped;mapped.movement.forward=-my;mapped.movement.right=mx;mapped.movement.jump=r.jump;
 mapped.yaw_delta=lx*c.look_sensitivity*dt;
 const float desired=std::max(-c.max_pitch_radians,std::min(c.max_pitch_radians,pitch-ly*c.look_sensitivity*dt));
 mapped.pitch_delta=desired-pitch;out=mapped;return true;
}
} }
