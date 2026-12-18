#include "sandbox_session.hpp"

#include <cmath>

namespace sandbox { namespace game {

SandboxSession::SandboxSession(const bsp::Document& map, IRawSandboxPad& pad)
    : player_collision_(map), prop_collision_(map), world_(&prop_collision_),
      spawn_service_(registry_, world_), spawn_menu_model_(registry_),
      spawn_menu_(spawn_menu_model_, spawn_service_), physics_gun_(world_),
      physics_gun_controller_(physics_gun_), player_controller_(),
      game_loop_(player_controller_, player_collision_, world_, spawn_menu_,
                 physics_gun_controller_),
      camera_controller_(), input_adapter_(camera_controller_),
      runtime_(pad, input_adapter_, game_loop_) {
    ready_ = register_builtin_props();
    choose_map_spawn(map);
}

bool SandboxSession::register_builtin_props() {
    const SpawnableDefinition builtins[] = {
        {"props.wood_crate", "Wooden Crate", SpawnCategory::Props,
         "models/props_junk/wood_crate001a.mdl", "A basic physics prop", {}, true},
        {"props.oil_drum", "Oil Drum", SpawnCategory::Props,
         "models/props_c17/oildrum001.mdl", "A metal barrel prop", {}, true},
        {"props.chair", "Wooden Chair", SpawnCategory::Props,
         "models/props_c17/furniturechair001a.mdl", "A chair prop", {}, true}
    };
    for (const SpawnableDefinition& definition : builtins)
        if (!registry_.add(definition)) return false;
    spawn_menu_model_.refresh();
    return true;
}

void SandboxSession::choose_map_spawn(const bsp::Document& map) {
    const std::vector<bsp::SpawnPoint>& spawns = map.player_spawns();
    if (spawns.empty()) return;
    const bsp::SpawnPoint& spawn = spawns.front();
    player_.position = {spawn.origin[0], spawn.origin[1], spawn.origin[2] + 36.0f};
    if (spawn.has_angles && std::isfinite(spawn.angles[1]))
        player_.yaw_radians = spawn.angles[1] * 0.01745329251994329577f;
}

bool SandboxSession::tick(float frame_seconds, SandboxFrameResult& result,
                          SandboxCamera& camera) {
    if (!ready_) return false;
    return runtime_.tick(player_, frame_seconds, result, camera);
}

} }
