#include "../src/game/player_controller.hpp"
#include "../src/game/controller_input.hpp"
#include <cassert>
#include <cmath>
class EmptyWorld final:public sandbox::game::IPlayerCollision{public:bool trace(const sandbox::bsp::Vec3&,const sandbox::bsp::Vec3&,const sandbox::bsp::Vec3&,sandbox::bsp::TraceResult&)const override{return false;}};
class FloorAndWall final:public sandbox::game::IPlayerCollision{
public:
 bool trace(const sandbox::bsp::Vec3&a,const sandbox::bsp::Vec3&b,const sandbox::bsp::Vec3&h,sandbox::bsp::TraceResult&r)const override{
  float f=1.0f; sandbox::bsp::Vec3 n{}; bool hit=false;
  const float floor=h.z;
  if(a.z>=floor&&b.z<floor&&a.z!=b.z){f=(a.z-floor)/(a.z-b.z);n={0,0,1};hit=true;}
  const float wall=100.0f-h.x;
  if(a.x<=wall&&b.x>wall&&a.x!=b.x){const float wf=(wall-a.x)/(b.x-a.x);if(!hit||wf<f){f=wf;n={-1,0,0};hit=true;}}
  r={};r.fraction=f;r.end_position={a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f,a.z+(b.z-a.z)*f};r.normal=n;r.hit=hit;
  return true;
 }
};
int main(){
 sandbox::game::PlayerController c;sandbox::game::PlayerState p;EmptyWorld empty;
 assert(c.step(p,{1,0,false},empty,1.0f/60));assert(p.velocity.x>0&&p.position.x>0);
 const float speed=std::sqrt(p.velocity.x*p.velocity.x+p.velocity.y*p.velocity.y);assert(speed<=320.01f);
 p={};p.yaw_radians=1.57079632679f;assert(c.step(p,{1,0,false},empty,1.0f/60));assert(std::fabs(p.velocity.x)<0.001f&&p.velocity.y>0);
 p={};p.grounded=true;assert(c.step(p,{0,0,true},empty,1.0f/60));assert(!p.grounded&&p.velocity.z>0);
 const auto old=p.position;assert(!c.step(p,{0,0,false},empty,0));assert(p.position.x==old.x&&p.position.y==old.y&&p.position.z==old.z);
 p.yaw_radians=std::nanf("");assert(!c.step(p,{0,0,false},empty,1.0f/60));
 FloorAndWall world;
 p={};p.position={0,0,64};
 for(int frame=0;frame<90&&!p.grounded;++frame)assert(c.step(p,{0,0,false},world,1.0f/60));
 assert(p.grounded);assert(std::fabs(p.position.z-36.0f)<0.02f);assert(std::fabs(p.velocity.z)<0.001f);
 assert(c.step(p,{1,0,false},world,1.0f/60));
 for(int frame=0;frame<120;++frame)assert(c.step(p,{1,0,false},world,1.0f/60));
 assert(p.position.x<=84.02f);assert(std::fabs(p.velocity.x)<0.001f);
 sandbox::game::RawControllerState raw; sandbox::game::MappedControllerInput mapped;
 raw.left_y=-1.0f;raw.right_x=1.0f;raw.right_y=-1.0f;raw.jump=true;
 assert(sandbox::game::map_controller_input(raw,{},1.0f/60.0f,1.40f,mapped));
 assert(mapped.movement.forward>0.99f&&mapped.movement.jump);
 assert(mapped.yaw_delta>0&&mapped.pitch_delta>0);
 assert(std::fabs((1.44f+mapped.pitch_delta)-1.45f)<0.0001f);
 raw={};raw.left_x=0.05f;assert(sandbox::game::map_controller_input(raw,{},1.0f/60.0f,0,mapped));assert(mapped.movement.right==0);
 raw.left_x=std::nanf("");const auto prior=mapped;assert(!sandbox::game::map_controller_input(raw,{},1.0f/60.0f,0,mapped));assert(mapped.movement.right==prior.movement.right);
 return 0;
}