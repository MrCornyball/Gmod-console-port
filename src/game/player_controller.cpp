#include "player_controller.hpp"
#include <algorithm>
#include <cmath>
namespace sandbox { namespace game {
namespace {
float dot(const bsp::Vec3&a,const bsp::Vec3&b){return a.x*b.x+a.y*b.y+a.z*b.z;}
bsp::Vec3 add(const bsp::Vec3&a,const bsp::Vec3&b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
bsp::Vec3 sub(const bsp::Vec3&a,const bsp::Vec3&b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
bsp::Vec3 scale(const bsp::Vec3&a,float s){return {a.x*s,a.y*s,a.z*s};}
bool finite(const bsp::Vec3&v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
}
bool BspPlayerCollision::trace(const bsp::Vec3&a,const bsp::Vec3&b,const bsp::Vec3&h,bsp::TraceResult&r)const{
 r=bsp::TraceResult{};
 r.end_position=b;
 map_.trace_hull(a,b,h,1u,r);
 return true;
}
bool PlayerController::step(PlayerState&s,const PlayerInput&i,const IPlayerCollision&world,float dt)const{
 if(!finite(s.position)||!finite(s.velocity)||!std::isfinite(s.yaw_radians)||!std::isfinite(i.forward)||!std::isfinite(i.right)||!std::isfinite(dt)||dt<=0.0f||dt>0.1f||!finite(config_.half_extents)||config_.half_extents.x<0||config_.half_extents.y<0||config_.half_extents.z<0)return false;
 const float il=std::sqrt(i.forward*i.forward+i.right*i.right),is=il>1.0f?1.0f/il:1.0f;
 const float cs=std::cos(s.yaw_radians),sn=std::sin(s.yaw_radians);
 const float wish_x=(i.forward*cs-i.right*sn)*is*config_.max_speed;
 const float wish_y=(i.forward*sn+i.right*cs)*is*config_.max_speed;
 if(s.grounded){const float speed=std::sqrt(s.velocity.x*s.velocity.x+s.velocity.y*s.velocity.y);if(speed>0){const float next=std::max(0.0f,speed-std::max(speed,config_.stop_speed)*config_.friction*dt);s.velocity.x*=next/speed;s.velocity.y*=next/speed;}}
 const float accel=s.grounded?config_.acceleration:config_.air_acceleration,ax=wish_x-s.velocity.x,ay=wish_y-s.velocity.y,al=std::sqrt(ax*ax+ay*ay),limit=accel*dt;
 if(al>limit&&al>0){s.velocity.x+=ax/al*limit;s.velocity.y+=ay/al*limit;}else{s.velocity.x=wish_x;s.velocity.y=wish_y;}
 if(s.grounded&&i.jump){s.velocity.z=config_.jump_speed;s.grounded=false;}if(!s.grounded)s.velocity.z-=config_.gravity*dt;
 const bsp::Vec3 target=add(s.position,scale(s.velocity,dt));bsp::TraceResult hit;
 if(world.trace(s.position,target,config_.half_extents,hit)){if(hit.start_solid&&hit.all_solid)return false;s.position=hit.end_position;if(hit.hit){const float into=dot(s.velocity,hit.normal);if(into<0)s.velocity=sub(s.velocity,scale(hit.normal,into));}}else s.position=target;
 bsp::Vec3 down=s.position;down.z-=config_.ground_probe;bsp::TraceResult ground;s.grounded=false;
 if(s.velocity.z<=0&&world.trace(s.position,down,config_.half_extents,ground)&&ground.hit&&ground.normal.z>0.55f){s.position=ground.end_position;s.velocity.z=0;s.grounded=true;}
 return true;
}
} }
