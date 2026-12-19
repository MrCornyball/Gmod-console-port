#include "addon_manifest.hpp"
#include "sandbox_registry.hpp"

#include <algorithm>
#include <cctype>
#include <set>

namespace sandbox { namespace game {
namespace {

void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}

bool valid_semver(const std::string& value) {
    unsigned components = 0;
    std::size_t start = 0;
    while (start < value.size()) {
        const std::size_t end = value.find('.', start);
        const std::size_t stop = end == std::string::npos ? value.size() : end;
        if (stop == start) return false;
        if (stop - start > 1 && value[start] == '0') return false;
        for (std::size_t i = start; i < stop; ++i)
            if (value[i] < '0' || value[i] > '9') return false;
        ++components;
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return components == 3 && !value.empty() && value.back() != '.';
}

bool valid_hash(const std::string& hash) {
    if (hash.size() != 64) return false;
    for (unsigned char c : hash)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

bool allowed_payload_path(const std::string& path) {
    const std::size_t dot = path.find_last_of('.');
    if (dot == std::string::npos) return false;
    std::string extension = path.substr(dot);
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    static const char* allowed[] = {
        ".lua", ".json", ".txt", ".png", ".jpg", ".jpeg",
        ".vmt", ".vtf", ".mdl", ".vtx", ".vvd", ".phy",
        ".wav", ".ogg", ".mp3", ".bsp"
    };
    for (const char* candidate : allowed)
        if (extension == candidate) return true;
    return false;
}

} // namespace

bool validate_addon_manifest(const AddonManifest& manifest,
                             std::uint32_t supported_api_version,
                             std::string* error) {
    if (!is_valid_spawnable_id(manifest.id)) {
        set_error(error, "addon ID is invalid");
        return false;
    }
    if (manifest.name.empty() || manifest.name.size() > 128 ||
        manifest.author.empty() || manifest.author.size() > 96 ||
        manifest.name.find_first_of("\\r\\n") != std::string::npos ||
        manifest.author.find_first_of("\\r\\n") != std::string::npos) {
        set_error(error, "addon name or author is invalid");
        return false;
    }
    if (!valid_semver(manifest.version)) {
        set_error(error, "addon version must be numeric major.minor.patch");
        return false;
    }
    if (manifest.format_version != 1) {
        set_error(error, "unsupported addon package format version");
        return false;
    }
    if (manifest.game_api_version != supported_api_version) {
        set_error(error, "addon targets an incompatible game API version");
        return false;
    }
    if (manifest.files.empty() || manifest.files.size() > kAddonMaxFileCount) {
        set_error(error, "addon must contain between 1 and 256 files");
        return false;
    }

    std::set<std::string> paths;
    std::uint64_t total_bytes = 0;
    for (const AddonFileEntry& file : manifest.files) {
        if (!is_safe_asset_path(file.path) || !allowed_payload_path(file.path)) {
            set_error(error, "addon contains an unsafe or unsupported payload path");
            return false;
        }
        if (!paths.insert(file.path).second) {
            set_error(error, "addon contains duplicate payload paths");
            return false;
        }
        if (!valid_hash(file.sha256)) {
            set_error(error, "payload SHA-256 must be 64 lowercase hexadecimal characters");
            return false;
        }
        if (file.size_bytes == 0 || file.size_bytes > kAddonMaxFileBytes ||
            total_bytes > kAddonMaxPackageBytes - file.size_bytes) {
            set_error(error, "addon payload exceeds size limits");
            return false;
        }
        total_bytes += file.size_bytes;
    }
    if (error) error->clear();
    return true;
}

} }
