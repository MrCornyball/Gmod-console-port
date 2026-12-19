#pragma once

#include "addon_installer.hpp"

#include <cstddef>

namespace sandbox { namespace game {

constexpr std::size_t kAddonMaxArchiveBytes =
    static_cast<std::size_t>(kAddonMaxPackageBytes) + 64u * 1024u +
    kAddonMaxFileCount * 246u + 8u + 4u + 4u;

// Parses the uncompressed SBOXADD1 package container. All lengths are bounded;
// payload paths and hashes are subsequently checked by AddonInstaller.
class AddonPackageArchive {
public:
    static bool parse(const std::string& bytes, std::uint32_t supported_api_version,
                      AddonManifest& manifest,
                      std::vector<AddonPayload>& payloads,
                      std::string* error = nullptr);
};

} } // namespace sandbox::game
