#include "addon_installer.hpp"

#include <map>

namespace sandbox { namespace game {
namespace {

void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}

std::string serialize_manifest(const AddonManifest& manifest) {
    std::string text;
    text += "id=" + manifest.id + "\\n";
    text += "name=" + manifest.name + "\\n";
    text += "author=" + manifest.author + "\\n";
    text += "version=" + manifest.version + "\\n";
    text += "format_version=" + std::to_string(manifest.format_version) + "\\n";
    text += "game_api_version=" + std::to_string(manifest.game_api_version) + "\\n";
    for (const AddonFileEntry& file : manifest.files) {
        text += "file=" + file.path + "|" + file.sha256 + "|" +
                std::to_string(file.size_bytes) + "\\n";
    }
    return text;
}

} // namespace

AddonInstaller::AddonInstaller(std::uint32_t supported_api_version,
                               IAddonHashVerifier& verifier,
                               IAddonStorageTransaction& storage)
    : supported_api_version_(supported_api_version),
      verifier_(verifier), storage_(storage) {}

bool AddonInstaller::install(const AddonManifest& manifest,
                             const std::vector<AddonPayload>& payloads,
                             std::string* error) {
    if (!validate_addon_manifest(manifest, supported_api_version_, error))
        return false;
    if (payloads.size() != manifest.files.size()) {
        set_error(error, "downloaded payload count does not match manifest");
        return false;
    }

    std::map<std::string, const AddonPayload*> by_path;
    for (const AddonPayload& payload : payloads) {
        if (!by_path.insert(std::make_pair(payload.path, &payload)).second) {
            set_error(error, "download contains duplicate payload paths");
            return false;
        }
    }

    for (const AddonFileEntry& file : manifest.files) {
        const auto found = by_path.find(file.path);
        if (found == by_path.end()) {
            set_error(error, "download is missing a manifest payload");
            return false;
        }
        const std::string& bytes = found->second->bytes;
        if (bytes.empty() || bytes.size() != file.size_bytes) {
            set_error(error, "downloaded payload size does not match manifest");
            return false;
        }
        if (!verifier_.matches_sha256(bytes, file.sha256)) {
            set_error(error, "downloaded payload SHA-256 verification failed");
            return false;
        }
    }

    if (!storage_.begin(manifest.id, manifest.version)) {
        set_error(error, "could not begin addon installation transaction");
        return false;
    }

    if (!storage_.write_file("addon.manifest", serialize_manifest(manifest))) {
        storage_.rollback();
        set_error(error, "could not stage addon manifest; installation rolled back");
        return false;
    }

    for (const AddonFileEntry& file : manifest.files) {
        const AddonPayload* payload = by_path[file.path];
        if (!storage_.write_file(file.path, payload->bytes)) {
            storage_.rollback();
            set_error(error, "could not stage addon payload; installation rolled back");
            return false;
        }
    }
    if (!storage_.commit()) {
        storage_.rollback();
        set_error(error, "could not commit addon installation; installation rolled back");
        return false;
    }
    if (error) error->clear();
    return true;
}

} }
