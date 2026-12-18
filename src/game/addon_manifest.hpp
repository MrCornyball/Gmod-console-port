#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace sandbox { namespace game {

struct AddonFileEntry {
    std::string path;
    std::string sha256;
    std::uint64_t size_bytes = 0;
};

struct AddonManifest {
    std::string id;
    std::string name;
    std::string author;
    std::string version;
    std::uint32_t format_version = 1;
    std::uint32_t game_api_version = 1;
    std::vector<AddonFileEntry> files;
};

constexpr std::uint64_t kAddonMaxFileBytes = 32ull * 1024ull * 1024ull;
constexpr std::uint64_t kAddonMaxPackageBytes = 128ull * 1024ull * 1024ull;
constexpr std::size_t kAddonMaxFileCount = 256;

bool validate_addon_manifest(const AddonManifest& manifest,
                             std::uint32_t supported_api_version,
                             std::string* error = nullptr);

} }
