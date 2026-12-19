#include "sandbox_session.hpp"
#include "../engine/studio/studio_model_loader.hpp"

#include <cmath>

namespace sandbox { namespace game {

SandboxSession::SandboxSession(const bsp::Document& map, IRawSandboxPad& pad,
                               bsp::IFileSource* model_files,
                               IInstalledAddonSource* installed_addons,\n                               IAddonStateStore* addon_state_store)
    : player_collision_(map), prop_collision_(map), world_(&prop_collision_),
      spawn_service_(registry_, world_), spawn_menu_model_(registry_),
      addon_catalog_(1), addon_catalog_controller_(addon_catalog_),
      spawn_menu_(spawn_menu_model_, spawn_service_, &addon_catalog_controller_), physics_gun_(world_),
      physics_gun_controller_(physics_gun_), player_controller_(),
      game_loop_(player_controller_, player_collision_, world_, spawn_menu_,
                 physics_gun_controller_),
      camera_controller_(), input_adapter_(camera_controller_),
      runtime_(pad, input_adapter_, game_loop_),\n      addon_state_store_(addon_state_store) {
    ready_ = register_builtin_props();
    if (ready_ && installed_addons) {
        AddonDiscoveryService discovery(addon_catalog_, *installed_addons);
        // Addon storage problems must not prevent offline sandbox startup.
        discovery.refresh(nullptr);
    }
    choose_map_spawn(map);
    // Load optional MDL metadata when the platform content source contains
    // the model files. Missing assets keep the conservative proxy bounds.
    if (ready_ && model_files) {
        studio::StudioModelLoader loader;
        for (std::size_t i = 0; i < registry_.size(); ++i) {
            const SpawnableDefinition* definition = registry_.at(i);
            if (!definition || definition->model_path.empty()) continue;
            studio::StudioModelAsset model;
            if (!loader.load(*model_files, definition->model_path, model))
                continue;
            const SpawnVector3 mins = {model.hull_mins.x, model.hull_mins.y,
                                       model.hull_mins.z};
            const SpawnVector3 maxs = {model.hull_maxs.x, model.hull_maxs.y,
                                       model.hull_maxs.z};
            world_.register_model_bounds(definition->model_path, mins, maxs);
            // Geometry is cached only when all three Source model files parse.
            // Missing or unsupported models retain the visible box fallback.
            if (loader.load_vertex_data(*model_files, model) &&
                loader.load_optimized_mesh(*model_files, model) &&
                !model.vertices.empty() && !model.indices.empty())
                model_assets_.push_back(std::move(model));
        }
    }
}

const studio::StudioModelAsset* SandboxSession::model_asset(
    const std::string& path) const {
    for (const studio::StudioModelAsset& asset : model_assets_)
        if (asset.source_path == path) return &asset;
    return nullptr;
}

bool SandboxSession::register_builtin_props() {
    const auto add_prop = [this](const char* id, const char* name,
                                 const char* model, const char* description) {
        SpawnableDefinition definition;
        definition.id = id;
        definition.name = name;
        definition.category = SpawnCategory::Props;
        definition.model_path = model;
        definition.description = description;
        definition.enabled = true;
        return registry_.add(definition);
    };
    if (!add_prop("props.wood_crate", "Wooden Crate",
                  "models/props_junk/wood_crate001a.mdl",
                  "A basic physics prop")) return false;
    if (!add_prop("props.oil_drum", "Oil Drum",
                  "models/props_c17/oildrum001.mdl",
                  "A metal barrel prop")) return false;
    if (!add_prop("props.chair", "Wooden Chair",
                  "models/props_c17/furniturechair001a.mdl",
                  "A chair prop")) return false;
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
