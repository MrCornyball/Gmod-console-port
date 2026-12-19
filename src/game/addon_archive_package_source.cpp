#include "addon_archive_package_source.hpp"

namespace sandbox { namespace game {
namespace {
void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}
}

AddonArchivePackageSource::AddonArchivePackageSource(
    IAddonArchiveTransport& transport, std::uint32_t supported_api_version)
    : transport_(transport), supported_api_version_(supported_api_version) {}

bool AddonArchivePackageSource::fetch(
    const std::string& addon_id, const std::string& version,
    AddonManifest& manifest, std::vector<AddonPayload>& payloads,
    std::string* error) {
    if (error) error->clear();
    std::string archive;
    if (!transport_.fetch_archive(addon_id, version, kAddonMaxArchiveBytes, archive, error))
        return false;
    AddonManifest parsed_manifest;
    std::vector<AddonPayload> parsed_payloads;
    if (!AddonPackageArchive::parse(archive, supported_api_version_,
                                    parsed_manifest, parsed_payloads, error))
        return false;
    if (parsed_manifest.id != addon_id || parsed_manifest.version != version) {
        set_error(error, "downloaded archive identity does not match requested addon version");
        return false;
    }
    manifest = std::move(parsed_manifest);
    payloads = std::move(parsed_payloads);
    return true;
}

} } // namespace sandbox::game
