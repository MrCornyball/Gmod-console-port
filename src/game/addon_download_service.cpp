#include "addon_download_service.hpp"

namespace sandbox { namespace game {
namespace {
void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}
bool same_package(const AddonManifest& expected, const AddonManifest& actual) {
    if (expected.id != actual.id || expected.version != actual.version ||
        expected.game_api_version != actual.game_api_version ||
        expected.format_version != actual.format_version ||
        expected.files.size() != actual.files.size()) return false;
    for (std::size_t i = 0; i < expected.files.size(); ++i) {
        const AddonFileEntry& a = expected.files[i];
        const AddonFileEntry& b = actual.files[i];
        if (a.path != b.path || a.sha256 != b.sha256 ||
            a.size_bytes != b.size_bytes) return false;
    }
    return true;
}
} // namespace

AddonDownloadService::AddonDownloadService(AddonCatalogModel& catalog,
    IAddonPackageSource& source, AddonInstaller& installer)
    : catalog_(catalog), source_(source), installer_(installer) {}

bool AddonDownloadService::install(const std::string& addon_id, std::string* error) {
    if (error) error->clear();
    const AddonCatalogItem* item = catalog_.find(addon_id);
    if (!item) { set_error(error, "addon is not present in the catalog"); return false; }
    if (!item->compatible) { set_error(error, "addon is incompatible with this game API"); return false; }
    if (item->installed) { set_error(error, "addon is already installed"); return false; }

    // Copy expected metadata before fetching; the catalog may be mutated by a UI
    // refresh while the transport is running in a future asynchronous adapter.
    const AddonManifest expected = item->manifest;
    AddonManifest received;
    std::vector<AddonPayload> payloads;
    std::string source_error;
    if (!source_.fetch(addon_id, expected.version, received, payloads, &source_error)) {
        if (error) *error = source_error.empty() ? "addon package download failed" : source_error;
        return false;
    }
    if (!same_package(expected, received)) {
        set_error(error, "downloaded manifest does not match the selected catalog version");
        return false;
    }

    // Re-check live catalog state after transport returns. A refresh or a
    // second UI action may have replaced/removed this version while fetching.
    const AddonCatalogItem* current = catalog_.find(addon_id);
    if (!current || !current->compatible ||
        current->manifest.version != expected.version ||
        !same_package(expected, current->manifest)) {
        set_error(error, "catalog entry changed while the addon package was downloading");
        return false;
    }
    if (current->installed) {
        set_error(error, "addon became installed while the package was downloading");
        return false;
    }

    if (!installer_.install(received, payloads, error)) return false;
    if (!catalog_.set_installed(addon_id, true)) {
        set_error(error, "addon installed but catalog state could not be updated");
        return false;
    }
    return true;
}

} } // namespace sandbox::game
