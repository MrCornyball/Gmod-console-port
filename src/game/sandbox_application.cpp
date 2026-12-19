#include "sandbox_application.hpp"

#include <memory>

namespace sandbox { namespace game {

SandboxApplication::SandboxApplication(bsp::IFileSource& files, IRawSandboxPad& pad,
                                       IInstalledAddonSource* installed_addons,
                                       IAddonStateStore* addon_state_store,
                                       IAddonCatalogSource* addon_catalog_source)
    : files_(files), pad_(pad), installed_addons_(installed_addons),
      addon_state_store_(addon_state_store),
      addon_catalog_source_(addon_catalog_source) {}

bool SandboxApplication::start(const std::string& map_path, std::string* error) {
    if (session_) {
        if (error) *error = "sandbox application is already running";
        return false;
    }
    if (!loader_.load(files_, map_path, map_asset_, error)) return false;

    std::unique_ptr<SandboxSession> candidate(
        new SandboxSession(map_asset_.document, pad_, &files_, installed_addons_,
                           addon_state_store_, addon_catalog_source_));
    if (!candidate->ready()) {
        if (error) *error = "sandbox session initialization failed";
        return false;
    }
    session_ = std::move(candidate);
    if (error) error->clear();
    return true;
}

void SandboxApplication::stop() {
    // Destroy the session first: it holds references into map_asset_.
    session_.reset();
    map_asset_ = bsp::MapAsset{};
}

bool SandboxApplication::tick(float frame_seconds, SandboxFrameResult& result,
                              SandboxCamera& camera) {
    return session_ && session_->tick(frame_seconds, result, camera);
}

} } // namespace sandbox::game
