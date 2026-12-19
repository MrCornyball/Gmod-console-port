#include "addon_package_archive.hpp"

#include <algorithm>
#include <cstdlib>
#include <set>
#include <utility>

namespace sandbox { namespace game {
namespace {
constexpr char kMagic[8] = {'S','B','O','X','A','D','D','1'};
constexpr std::size_t kHeaderBytes = 8 + 4;
constexpr std::size_t kMaxManifestBytes = 64u * 1024u;

void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}

bool read_u16(const std::string& bytes, std::size_t& offset, std::uint16_t& value) {
    if (offset > bytes.size() || bytes.size() - offset < 2) return false;
    value = static_cast<std::uint16_t>(
        static_cast<unsigned char>(bytes[offset]) |
        (static_cast<unsigned char>(bytes[offset + 1]) << 8));
    offset += 2;
    return true;
}

bool read_u32(const std::string& bytes, std::size_t& offset, std::uint32_t& value) {
    if (offset > bytes.size() || bytes.size() - offset < 4) return false;
    value = static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[offset])) |
        (static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[offset + 1])) << 8) |
        (static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[offset + 2])) << 16) |
        (static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[offset + 3])) << 24);
    offset += 4;
    return true;
}

bool parse_number(const std::string& value, std::uint32_t& out) {
    if (value.empty()) return false;
    char* end = nullptr;
    const unsigned long parsed = std::strtoul(value.c_str(), &end, 10);
    if (!end || *end || parsed > UINT32_MAX) return false;
    out = static_cast<std::uint32_t>(parsed);
    return true;
}

bool parse_manifest_text(const std::string& text, AddonManifest& manifest) {
    std::set<std::string> seen;
    std::size_t cursor = 0;
    while (cursor < text.size()) {
        const std::size_t newline = text.find('\n', cursor);
        const std::size_t end = newline == std::string::npos ? text.size() : newline;
        std::string line = text.substr(cursor, end - cursor);
        cursor = newline == std::string::npos ? text.size() : newline + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        const std::size_t equals = line.find('=');
        if (equals == std::string::npos || equals == 0) return false;
        const std::string key = line.substr(0, equals);
        const std::string value = line.substr(equals + 1);
        if (key == "file") {
            const std::size_t first = value.find('|');
            const std::size_t second = first == std::string::npos
                ? std::string::npos : value.find('|', first + 1);
            if (first == std::string::npos || second == std::string::npos ||
                value.find('|', second + 1) != std::string::npos ||
                manifest.files.size() >= kAddonMaxFileCount) return false;
            AddonFileEntry entry;
            entry.path = value.substr(0, first);
            entry.sha256 = value.substr(first + 1, second - first - 1);
            const std::string size = value.substr(second + 1);
            if (size.empty()) return false;
            char* end_ptr = nullptr;
            const unsigned long long parsed = std::strtoull(size.c_str(), &end_ptr, 10);
            if (!end_ptr || *end_ptr || parsed > kAddonMaxFileBytes) return false;
            entry.size_bytes = static_cast<std::uint64_t>(parsed);
            manifest.files.push_back(entry);
            continue;
        }
        if (!seen.insert(key).second) return false;
        if (key == "id") manifest.id = value;
        else if (key == "name") manifest.name = value;
        else if (key == "author") manifest.author = value;
        else if (key == "version") manifest.version = value;
        else if (key == "format_version") {
            if (!parse_number(value, manifest.format_version)) return false;
        } else if (key == "game_api_version") {
            if (!parse_number(value, manifest.game_api_version)) return false;
        } else return false;
    }
    return seen.count("id") && seen.count("name") && seen.count("author") &&
           seen.count("version") && seen.count("format_version") &&
           seen.count("game_api_version") && !manifest.files.empty();
}
} // namespace

bool AddonPackageArchive::parse(const std::string& bytes,
                                std::uint32_t supported_api_version,
                                AddonManifest& manifest,
                                std::vector<AddonPayload>& payloads,
                                std::string* error) {
    if (error) error->clear();
    if (bytes.size() < kHeaderBytes || bytes.size() > kAddonMaxPackageBytes + kMaxManifestBytes +\n        kAddonMaxFileCount * 246u + kHeaderBytes + 4u) {
        set_error(error, "addon package archive size is invalid");
        return false;
    }
    if (bytes.compare(0, sizeof(kMagic), kMagic, sizeof(kMagic)) != 0) {
        set_error(error, "addon package archive magic is invalid");
        return false;
    }
    std::size_t offset = sizeof(kMagic);
    std::uint32_t manifest_size = 0;
    if (!read_u32(bytes, offset, manifest_size) || manifest_size == 0 ||
        manifest_size > kMaxManifestBytes || offset > bytes.size() ||
        bytes.size() - offset < manifest_size) {
        set_error(error, "addon package manifest length is invalid");
        return false;
    }
    AddonManifest parsed_manifest;
    if (!parse_manifest_text(bytes.substr(offset, manifest_size), parsed_manifest)) {
        set_error(error, "addon package manifest is malformed");
        return false;
    }
    offset += manifest_size;
    if (!validate_addon_manifest(parsed_manifest, supported_api_version, error))
        return false;

    std::uint32_t payload_count = 0;
    if (!read_u32(bytes, offset, payload_count) ||
        payload_count != parsed_manifest.files.size()) {
        set_error(error, "addon package payload count does not match manifest");
        return false;
    }
    std::vector<AddonPayload> parsed_payloads;
    std::set<std::string> seen_paths;
    parsed_payloads.reserve(payload_count);
    for (std::uint32_t i = 0; i < payload_count; ++i) {
        std::uint16_t path_size = 0;
        std::uint32_t data_size = 0;
        if (!read_u16(bytes, offset, path_size) || path_size == 0 ||
            offset > bytes.size() || bytes.size() - offset < path_size) {
            set_error(error, "addon package payload path is truncated");
            return false;
        }
        AddonPayload payload;
        payload.path.assign(bytes.data() + offset, path_size);
        offset += path_size;
        if (!seen_paths.insert(payload.path).second ||
            !read_u32(bytes, offset, data_size) ||
            data_size > kAddonMaxFileBytes || offset > bytes.size() ||
            bytes.size() - offset < data_size) {
            set_error(error, "addon package payload entry is invalid");
            return false;
        }
        const auto declared = std::find_if(parsed_manifest.files.begin(),
            parsed_manifest.files.end(), [&](const AddonFileEntry& file) {
                return file.path == payload.path;
            });
        if (declared == parsed_manifest.files.end() ||
            declared->size_bytes != data_size) {
            set_error(error, "addon package payload size does not match manifest");
            return false;
        }
        payload.bytes.assign(bytes.data() + offset, data_size);
        offset += data_size;
        parsed_payloads.push_back(std::move(payload));
    }
    if (offset != bytes.size()) {
        set_error(error, "addon package contains trailing data");
        return false;
    }
    manifest = std::move(parsed_manifest);
    payloads = std::move(parsed_payloads);
    return true;
}

} } // namespace sandbox::game
