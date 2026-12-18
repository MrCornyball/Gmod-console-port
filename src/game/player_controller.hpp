#pragma once
#include "../engine/bsp/bsp_reader.hpp"
namespace sandbox { namespace game {
struct PlayerInput { float forward=0.0f, right=0.0f; bool jump=false; };
struct PlayerState { bsp::Vec3 position{0.0f,0.0f,64.0f}; bsp::Vec3 velocity{0.0f,0.0f,0.0f}; float yaw_radians=0.0f; bool grounded=false; };
struct PlayerConfig { bsp::Vec3 half_extents{16.0f,16.0f,36.0f}; float acceleration=1200.0f,air_acceleration=300.0f,friction=8.0f,max_speed=320.0f,gravity=800.0f,jump_speed=268.0f,ground_probe=2.0f,stop_speed=80.0f; };
class IPlayerCollision { public: virtual ~IPlayerCollision()=default; virtual bool trace(const bsp::Vec3&,const bsp::Vec3&,const bsp::Vec3&,bsp::TraceResult&) const=0; };
class BspPlayerCollision final : public IPlayerCollision { public: explicit BspPlayerCollision(const bsp::Document& map):map_(map){} bool trace(const bsp::Vec3&,const bsp::Vec3&,const bsp::Vec3&,bsp::TraceResult&) const override; private: const bsp::Document& map_; };
class PlayerController { public: explicit PlayerController(PlayerConfig config=PlayerConfig{}):config_(config){} bool step(PlayerState&,const PlayerInput&,const IPlayerCollision&,float delta_seconds) const; private: PlayerConfig config_; };
} }
