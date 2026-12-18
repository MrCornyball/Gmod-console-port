#include "../src/game/player_controller.hpp"
#include <cassert>
#include <cmath>
class EmptyWorld final:public sandbox::game::IPlayerCollision{public:bool trace(const sandbox::bsp::Vec3&,const sandbox::bsp::Vec3&,const sandbox::bsp::Vec3&,sandbox::bsp::TraceResult&)const override{return false;}};
int main(){
 sandbox::game::PlayerController c;sandbox::game::PlayerState p;EmptyWorld w;
 assert(c.step(p,{1,0,false},w,1.0f/60));assert(p.velocity.x>0&&p.position.x>0);
 const float speed=std::sqrt(p.velocity.x*p.velocity.x+p.velocity.y*p.velocity.y);assert(speed<=320.01f);
 p={};p.yaw_radians=1.57079632679f;assert(c.step(p,{1,0,false},w,1.0f/60));assert(std::fabs(p.velocity.x)<0.001f&&p.velocity.y>0);
 p={};p.grounded=true;assert(c.step(p,{0,0,true},w,1.0f/60));assert(!p.grounded&&p.velocity.z>0);
 const auto old=p.position;assert(!c.step(p,{0,0,false},w,0));assert(p.position.x==old.x&&p.position.y==old.y&&p.position.z==old.z);
 p.yaw_radians=std::nanf("");assert(!c.step(p,{0,0,false},w,1.0f/60));
 return 0;
}