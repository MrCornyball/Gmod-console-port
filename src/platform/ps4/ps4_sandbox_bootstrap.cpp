#include "ps4_sandbox_bootstrap.hpp"
#include "../../game/addon_package_archive.hpp"

#include <orbis/libkernel.h>


#include <memory>
#include <utility>

#include <stdint.h>

extern "C" {
int32_t sceUserServiceInitialize(void*);
int32_t sceUserServiceGetInitialUser(int32_t*);
}

namespace {
struct UserServiceInitializeParams {
    uint32_t priority;
};
constexpr uint32_t kUserServiceLowestPriority = 0x2FFu;
}

namespace sandbox { namespace platform {

Ps4SandboxBootstrap::Ps4SandboxBootstrap(std::string content_root)
    : files_(std::move(content_root)),
      installed_addons_("/data/ps4_sandbox_addons"),
      addon_state_store_("/data/ps4_sandbox_addons_state.txt"),
      addon_storage_("/data/ps4_sandbox_addons"),
      local_addon_packages_("/data/ps4_sandbox_packages"),
      addon_scripts_("/data/ps4_sandbox_addons") {}

Ps4SandboxBootstrap::~Ps4SandboxBootstrap() {
    stop();
}

bool Ps4SandboxBootstrap::start_for_initial_user(const std::string& map_path,
                                                     std::string* error) {
    UserServiceInitializeParams parameters{};
    parameters.priority = kUserServiceLowestPriority;
    if (sceUserServiceInitialize(&parameters) < ORBIS_OK) {
        if (error) *error = "PS4 user service initialization failed";
        return false;
    }
    std::int32_t user_id = -1;
    if (sceUserServiceGetInitialUser(&user_id) < ORBIS_OK || user_id < 0) {
        if (error) *error = "no active PS4 user is available";
        return false;
    }
    return start(user_id, map_path, error);
}

bool Ps4SandboxBootstrap::start(std::int32_t user_id,
                                const std::string& map_path,
                                std::string* error) {
    if (application_ || pad_.is_open()) {
        if (error) *error = "PS4 sandbox is already running";
        return false;
    }
    if (!pad_.open(user_id)) {
        if (error) *error = "DualShock 4 initialization failed";
        return false;
    }

    std::unique_ptr<game::SandboxApplication> candidate(
        new game::SandboxApplication(files_, pad_, &installed_addons_,
                                      &addon_state_store_, nullptr, nullptr,
                                      &addon_hash_verifier_, &addon_storage_,
                                      &addon_scripts_, &lua_runtime_));
    if (!candidate->start(map_path, error)) {
        candidate->stop();
        pad_.close();
        return false;
    }
    application_ = std::move(candidate);
    discover_local_packages();
    if (error) error->clear();
    return true;
}

void Ps4SandboxBootstrap::discover_local_packages() {
    game::SandboxSession* session = application_ ? application_->session() : nullptr;
    if (!session) return;
    std::vector<std::pair<std::string, std::string>> packages;
    if (!local_addon_packages_.list_archives(packages, nullptr)) return;
    for (const auto& package : packages) {
        if (session->addon_catalog().find(package.first)) continue;
        std::string archive;
        if (!local_addon_packages_.fetch_archive(package.first, package.second,
                game::kAddonMaxArchiveBytes, archive, nullptr)) continue;
        game::AddonManifest manifest;
        std::vector<game::AddonPayload> payloads;
        if (!game::AddonPackageArchive::parse(archive, 1, manifest, payloads, nullptr) ||
            manifest.id != package.first || manifest.version != package.second)
            continue;
        game::AddonCatalogItem item;
        item.manifest = std::move(manifest);
        item.description = "LOCAL PACKAGE";
        item.package_size_bytes = archive.size();
        session->addon_catalog().add(std::move(item), nullptr);
    }
}

bool Ps4SandboxBootstrap::install_local_addon(
    const std::string& addon_id, const std::string& version,
    std::string* error) {
    if (!application_ || !application_->session()) {
        if (error) *error = "sandbox must be running before importing an addon";
        return false;
    }
    std::string archive;
    if (!local_addon_packages_.fetch_archive(
            addon_id, version, game::kAddonMaxArchiveBytes, archive, error))
        return false;
    game::AddonManifest manifest;
    std::vector<game::AddonPayload> payloads;
    if (!game::AddonPackageArchive::parse(archive, 1, manifest, payloads, error))
        return false;
    if (manifest.id != addon_id || manifest.version != version) {
        if (error) *error = "local addon package identity does not match its filename";
        return false;
    }
    return application_->session()->import_local_addon_package(archive, error);
}

void Ps4SandboxBootstrap::stop() {
    if (application_) {
        application_->stop();
        application_.reset();
    }
    pad_.close();
}

bool Ps4SandboxBootstrap::tick(float frame_seconds,
                               game::SandboxFrameResult& result,
                               game::SandboxCamera& camera) {
    if (!application_ || !application_->tick(frame_seconds, result, camera))
        return false;
    if (result.menu.addon_import_requested) {
        game::SandboxSession* session = application_->session();
        const game::AddonCatalogItem* selected = session
            ? session->spawn_menu_controller().selected_addon() : nullptr;
        if (selected) {
            const std::string addon_id = selected->manifest.id;
            const std::string version = selected->manifest.version;
            std::string import_error;
            if (install_local_addon(addon_id, version, &import_error))
                session->set_addon_import_status("IMPORT OK");
            else
                session->set_addon_import_status("IMPORT FAILED");
        } else if (session) {
            session->set_addon_import_status("NO PACKAGE");
        }
    }
    return true;
}

} } // namespace sandbox::platform
