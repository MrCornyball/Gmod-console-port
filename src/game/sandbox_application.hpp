#pragma once

#include "../engine/bsp/bsp_map_loader.hpp"
#include "sandbox_session.hpp"

#include <memory>
#include <string>

namespace sandbox { namespace game {

// Owns the loaded map before the session that references its collision data.
// The file source and pad are supplied by the platform layer and must outlive
// this application object.
class SandboxApplication {
public:
    SandboxApplication(bsp::IFileSource& files, IRawSandboxPad& pad,
                        IInstalledAddonSource* installed_addons = nullptr,
                        IAddonStateStore* addon_state_store = nullptr,
                        IAddonCatalogSource* addon_catalog_source = nullptr,
                        IAddonPackageSource* addon_package_source = nullptr,
                        IAddonHashVerifier* addon_hash_verifier = nullptr,
                        IAddonStorageTransaction* addon_storage = nullptr,
                        IAddonScriptSource* addon_script_source = nullptr,
                        IAddonScriptRuntime* addon_script_runtime = nullptr);

    bool start(const std::string& map_path, std::string* error = nullptr);
    void stop();
    bool tick(float frame_seconds, SandboxFrameResult& result,
              SandboxCamera& camera);

    bool ready() const { return static_cast<bool>(session_); }
    const bsp::MapAsset* map_asset() const {
        return session_ ? &map_asset_ : nullptr;
    }
    SandboxSession* session() { return session_.get(); }
    const SandboxSession* session() const { return session_.get(); }

private:
    bsp::IFileSource& files_;
    IRawSandboxPad& pad_;
    IInstalledAddonSource* installed_addons_;
    IAddonStateStore* addon_state_store_;
    IAddonCatalogSource* addon_catalog_source_;
    IAddonPackageSource* addon_package_source_;
    IAddonHashVerifier* addon_hash_verifier_;
    IAddonStorageTransaction* addon_storage_;
    IAddonScriptSource* addon_script_source_;
    IAddonScriptRuntime* addon_script_runtime_;
    bsp::MapLoader loader_;
    bsp::MapAsset map_asset_;
    std::unique_ptr<SandboxSession> session_;
};

} } // namespace sandbox::game
