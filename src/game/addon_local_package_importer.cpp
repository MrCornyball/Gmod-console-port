#include "addon_local_package_importer.hpp"

namespace sandbox { namespace game {
namespace {
void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}

bool same_package_identity(const AddonManifest& a, const AddonManifest& b) {
    if (a.id != b.id || a.version != b.version ||
        a.format_version != b.format_version ||
        a.game_api_version != b.game_api_version ||
        a.files.size() != b.files.size()) return false;
    for (std::size_t i = 0; i < a.files.size(); ++i) {
        if (a.files[i].path != b.files[i].path ||
            a.files[i].sha256 != b.files[i].sha256 ||
            a.files[i].size_bytes != b.files[i].size_bytes) return false;
    }
    return true;
}
}

AddonLocalPackageImporter::AddonLocalPackageImporter(
    AddonCatalogModel& catalog, std::uint32_t supported_api_version,
    AddonInstaller& installer)
    : catalog_(catalog), supported_api_version_(supported_api_version),
      installer_(installer) {}

bool AddonLocalPackageImporter::install(
    const std::string& archive_bytes, AddonCatalogItem* installed_item,
    std::string* error) {
    if (error) error->clear();
    AddonManifest manifest;
    std::vector<AddonPayload> payloads;
    if (!AddonPackageArchive::parse(archive_bytes, supported_api_version_,
                                    manifest, payloads, error))
        return false;

    const AddonCatalogItem* existing = catalog_.find(manifest.id);
    if (existing) {
        if (existing->installed) {
            set_error(error, "an addon with this ID is already installed");
            return false;
        }
        if (!same_package_identity(existing->manifest, manifest)) {
            set_error(error, "local package does not match the catalog entry");
            return false;
        }
    }

    if (!installer_.install(manifest, payloads, error)) return false;

    AddonCatalogItem item;
    item.manifest = manifest;
    item.compatible = manifest.game_api_version == supported_api_version_;
    item.installed = true;
    item.enabled = item.compatible;
    for (const AddonFileEntry& file : manifest.files)
        item.package_size_bytes += file.size_bytes;

    if (existing) {
        // Preserve user-owned favorite state while promoting the listed package
        // to installed. Do not replace the catalog entry until storage commits.
        const bool favorite = existing->favorite;
        if (!catalog_.set_installed(manifest.id, true) ||
            !catalog_.set_enabled(manifest.id, item.enabled)) {
            set_error(error, "addon installed but catalog state could not be updated");
            return false;
        }
        catalog_.set_favorite(manifest.id, favorite);
        const AddonCatalogItem* stored = catalog_.find(manifest.id);
        if (stored && installed_item) *installed_item = *stored;
    } else {
        if (!catalog_.add(item, error)) {
            set_error(error, "addon installed but could not be added to the catalog");
            return false;
        }
        if (installed_item) *installed_item = item;
    }
    return true;
}

} } // namespace sandbox::game
