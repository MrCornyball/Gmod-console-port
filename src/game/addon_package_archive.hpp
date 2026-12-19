#pragma once

#include "addon_installer.hpp"

namespace sandbox { namespace game {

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
