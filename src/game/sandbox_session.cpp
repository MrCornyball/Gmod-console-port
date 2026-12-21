#include "sandbox_session.hpp"
#include "../engine/studio/studio_model_loader.hpp"

#include <cmath>

namespace sandbox { namespace game {

SandboxSession::SandboxSession(const bsp::Document& map, IRawSandboxPad& pad,
                               bsp::IFileSource* model_files,
                               IInstalledAddonSource* installed_addons,
                               IAddonStateStore* addon_state_store,
                               IAddonCatalogSource* addon_catalog_source,
                               IAddonPackageSource* addon_package_source,
                               IAddonHashVerifier* addon_hash_verifier,
                               IAddonStorageTransaction* addon_storage,
                               IAddonScriptSource* addon_script_source,
                               IAddonScriptRuntime* addon_script_runtime)
    : player_collision_(map), prop_collision_(map), world_(&prop_collision_),
      spawn_service_(registry_, world_), spawn_menu_model_(registry_),
      addon_catalog_(1), addon_catalog_controller_(addon_catalog_),
      spawn_menu_(spawn_menu_model_, spawn_service_, &addon_catalog_controller_), physics_gun_(world_),
      physics_gun_controller_(physics_gun_), player_controller_(),
      game_loop_(player_controller_, player_collision_, world_, spawn_menu_,
                 physics_gun_controller_),
      camera_controller_(), input_adapter_(camera_controller_),
      runtime_(pad, input_adapter_, game_loop_),
      addon_state_store_(addon_state_store),
      addon_catalog_source_(addon_catalog_source),
      addon_package_source_(addon_package_source),
      addon_hash_verifier_(addon_hash_verifier), addon_storage_(addon_storage),
      addon_script_source_(addon_script_source),
      addon_script_runtime_(addon_script_runtime) {
    ready_ = register_builtin_props();
    if (ready_ && installed_addons) {
        AddonDiscoveryService discovery(addon_catalog_, *installed_addons);
        // Addon storage problems must not prevent offline sandbox startup.
        discovery.refresh(nullptr);
    }
    if (ready_ && addon_state_store_) {
        std::vector<AddonUserState> states;
        if (addon_state_store_->load(states, nullptr)) {
            for (const AddonUserState& state : states) {
                addon_catalog_.set_favorite(state.addon_id, state.favorite);
                addon_catalog_.set_enabled(state.addon_id, state.enabled);
            }
        }
    }
    if (ready_ && addon_script_source_ && addon_script_runtime_) {
        AddonScriptLoadService scripts(addon_catalog_, registry_,
                                       *addon_script_source_, *addon_script_runtime_);
        AddonScriptLoadResult load_result;
        std::string script_error;
        if (scripts.load_enabled(load_result, &script_error)) {
            spawn_menu_model_.refresh();
        } else {
            addon_import_status_ = "SCRIPT ERROR";
        }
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
                                 const char* model, const char* description,
                                 const char* subcategory) {
        SpawnableDefinition definition;
        definition.id = id;
        definition.name = name;
        definition.category = SpawnCategory::Props;
        definition.model_path = model;
        definition.description = description;
        definition.subcategory = subcategory;
        definition.enabled = true;
        return registry_.add(definition);
    };
    if (!add_prop("props.wood_crate", "Wooden Crate",
                  "models/props_junk/wood_crate001a.mdl",
                  "A basic physics prop", "Decoration")) return false;
    if (!add_prop("props.oil_drum", "Oil Drum",
                  "models/props_c17/oildrum001.mdl",
                  "A metal barrel prop", "Decoration")) return false;
    if (!add_prop("props.chair", "Wooden Chair",
                  "models/props_c17/furniturechair001a.mdl",
                  "A chair prop", "Furniture")) return false;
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
    if (!runtime_.tick(player_, frame_seconds, result, camera)) return false;
    if ((result.menu.favorite_changed || result.menu.addon_enabled_changed) &&
        addon_state_store_) save_addon_state();
    return true;
}

bool SandboxSession::refresh_addon_catalog(std::string* error) {
    if (!addon_catalog_source_) {
        if (error) *error = "no remote addon catalog source is configured";
        return false;
    }
    AddonCatalogRefreshService refresh(addon_catalog_, *addon_catalog_source_);
    return refresh.refresh(error);
}

bool SandboxSession::import_local_addon_package(
    const std::string& archive_bytes, std::string* error) {
    if (!addon_hash_verifier_ || !addon_storage_) {
        if (error) *error = "local addon installation services are unavailable";
        return false;
    }
    AddonInstaller installer(1, *addon_hash_verifier_, *addon_storage_);
    AddonLocalPackageImporter importer(addon_catalog_, 1, installer);
    if (!importer.install(archive_bytes, nullptr, error)) return false;
    save_addon_state();
    return true;
}

bool SandboxSession::install_addon(const std::string& addon_id, std::string* error) {
    if (!addon_package_source_ || !addon_hash_verifier_ || !addon_storage_) {
        if (error) *error = "addon package source, hash verifier, or storage is not configured";
        return false;
    }
    AddonInstaller installer(1, *addon_hash_verifier_, *addon_storage_);
    AddonDownloadService download(addon_catalog_, *addon_package_source_, installer);
    if (!download.install(addon_id, error)) return false;
    save_addon_state();
    if (error) error->clear();
    return true;
}

bool SandboxSession::save_addon_state() {
    if (!addon_state_store_) return true;
    std::vector<AddonUserState> states;
    for (std::size_t i = 0; i < addon_catalog_.size(); ++i) {
        const AddonCatalogItem* item = addon_catalog_.at(i);
        if (!item) continue;
        AddonUserState state;
        state.addon_id = item->manifest.id;
        state.enabled = item->enabled;
        state.favorite = item->favorite;
        states.push_back(state);
    }
    return addon_state_store_->save(states, nullptr);
}

} }
