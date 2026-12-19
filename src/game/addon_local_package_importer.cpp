#include "addon_local_package_importer.hpp"

namespace sandbox { namespace game {
namespace {
void set_error(std::string* error, const char* message) {
    if (error) *error = message;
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

    if (catalog_.find(manifest.id)) {
        set_error(error, "an addon with this ID is already in the catalog");
        return false;
    }

    if (!installer_.install(manifest, payloads, error)) return false;

    AddonCatalogItem item;
    item.manifest = manifest;
    item.compatible = manifest.game_api_version == supported_api_version_;
    item.installed = true;
    item.enabled = item.compatible;
    for (const AddonFileEntry& file : manifest.files)
        item.package_size_bytes += file.size_bytes;

    if (!catalog_.add(item, error)) {
        // The installer is transactional, but catalog insertion should be
        // guaranteed by the same manifest validation used by the parser.
        set_error(error, "addon installed but could not be added to the catalog");
        return false;
    }
    if (installed_item) *installed_item = item;
    return true;
}

} } // namespace sandbox::game
