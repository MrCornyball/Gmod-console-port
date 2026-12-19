#include "addon_discovery_service.hpp"

#include <set>

namespace sandbox { namespace game {
namespace {
void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}
} // namespace

AddonDiscoveryService::AddonDiscoveryService(AddonCatalogModel& catalog,
                                             IInstalledAddonSource& source)
    : catalog_(catalog), source_(source) {}

bool AddonDiscoveryService::refresh(std::string* error) {
    if (error) error->clear();
    std::vector<AddonManifest> manifests;
    std::string source_error;
    if (!source_.list_installed(manifests, &source_error)) {
        if (error) *error = source_error.empty()
            ? "could not scan installed addons" : source_error;
        return false;
    }

    // Reject duplicate IDs from disk instead of allowing ambiguous load order.
    std::set<std::string> ids;
    for (const AddonManifest& manifest : manifests) {
        if (!ids.insert(manifest.id).second) {
            set_error(error, "installed addon directory contains duplicate IDs");
            return false;
        }
        if (!validate_addon_manifest(manifest, manifest.game_api_version, error))
            return false;
    }

    // Mark prior entries absent until proven present in this successful scan.
    for (std::size_t i = 0; i < catalog_.size(); ++i) {
        const AddonCatalogItem* item = catalog_.at(i);
        if (item) catalog_.set_installed(item->manifest.id, false);
    }

    for (const AddonManifest& manifest : manifests) {
        AddonCatalogItem* unused = nullptr;
        (void)unused;
        if (catalog_.find(manifest.id)) {
            if (!catalog_.set_installed(manifest.id, true)) {
                set_error(error, "could not update installed addon state");
                return false;
            }
            continue;
        }
        AddonCatalogItem item;
        item.manifest = manifest;
        item.installed = true;
        if (!catalog_.add(item, error)) return false;
    }
    return true;
}

} } // namespace sandbox::game
