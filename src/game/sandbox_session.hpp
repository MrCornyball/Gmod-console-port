#pragma once

#include "../engine/bsp/bsp_map_loader.hpp"
#include "sandbox_runtime.hpp"
#include "addon_catalog_controller.hpp"
#include "addon_discovery_service.hpp"
#include "addon_state_store.hpp"
#include "addon_catalog_refresh_service.hpp"
#include "addon_download_service.hpp"
#include "addon_script_load_service.hpp"
#include "addon_local_package_importer.hpp"
#include "sandbox_world.hpp"
#include "../engine/studio/studio_model_loader.hpp"

#include <vector>

#include <string>

namespace sandbox { namespace game {

class SandboxSession {
public:
    SandboxSession(const bsp::Document& map, IRawSandboxPad& pad,
                   bsp::IFileSource* model_files = nullptr,
                   IInstalledAddonSource* installed_addons = nullptr,
                   IAddonStateStore* addon_state_store = nullptr,
                   IAddonCatalogSource* addon_catalog_source = nullptr,
                   IAddonPackageSource* addon_package_source = nullptr,
                   IAddonHashVerifier* addon_hash_verifier = nullptr,
                   IAddonStorageTransaction* addon_storage = nullptr,
                   IAddonScriptSource* addon_script_source = nullptr,
                   IAddonScriptRuntime* addon_script_runtime = nullptr);

    bool tick(float frame_seconds, SandboxFrameResult& result,
              SandboxCamera& camera);
    bool ready() const { return ready_; }
    bool refresh_addon_catalog(std::string* error = nullptr);
    bool install_addon(const std::string& addon_id, std::string* error = nullptr);
    bool import_local_addon_package(const std::string& archive_bytes,
                                    std::string* error = nullptr);
    void set_addon_import_status(const std::string& status) { addon_import_status_ = status; }
    const std::string& addon_import_status() const { return addon_import_status_; }

    PlayerState& player() { return player_; }
    const PlayerState& player() const { return player_; }
    SandboxWorld& world() { return world_; }
    const SandboxWorld& world() const { return world_; }
    const SandboxRegistry& registry() const { return registry_; }
    const SpawnMenuModel& spawn_menu_model() const { return spawn_menu_model_; }
    const AddonCatalogModel& addon_catalog() const { return addon_catalog_; }
    AddonCatalogModel& addon_catalog() { return addon_catalog_; }
    const SpawnMenuController& spawn_menu_controller() const { return spawn_menu_; }
    bool spawn_menu_open() const { return spawn_menu_.is_open(); }
    const studio::StudioModelAsset* model_asset(const std::string& path) const;

private:
    bool save_addon_state();
    bool register_builtin_props();
    void choose_map_spawn(const bsp::Document& map);

    BspPlayerCollision player_collision_;
    BspPropCollision prop_collision_;
    SandboxWorld world_;
    SandboxRegistry registry_;
    SpawnService spawn_service_;
    SpawnMenuModel spawn_menu_model_;
    AddonCatalogModel addon_catalog_;
    AddonCatalogController addon_catalog_controller_;
    SpawnMenuController spawn_menu_;
    PhysicsGun physics_gun_;
    PhysicsGunController physics_gun_controller_;
    PlayerController player_controller_;
    SandboxGameLoop game_loop_;
    SandboxCameraController camera_controller_;
    SandboxInputAdapter input_adapter_;
    SandboxRuntime runtime_;
    PlayerState player_;
    std::vector<studio::StudioModelAsset> model_assets_;
    IAddonStateStore* addon_state_store_ = nullptr;
    IAddonCatalogSource* addon_catalog_source_ = nullptr;
    IAddonPackageSource* addon_package_source_ = nullptr;
    IAddonHashVerifier* addon_hash_verifier_ = nullptr;
    IAddonStorageTransaction* addon_storage_ = nullptr;
    IAddonScriptSource* addon_script_source_ = nullptr;
    IAddonScriptRuntime* addon_script_runtime_ = nullptr;
    std::string addon_import_status_;
    bool ready_ = false;
};

} } // namespace sandbox::game
