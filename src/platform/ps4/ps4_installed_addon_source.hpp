#pragma once

#include "../../game/addon_discovery_service.hpp"

#include <string>

namespace sandbox { namespace platform {

// Reads <root>/<addon-id>/addon.manifest. The manifest is a bounded UTF-8
// key/value format; no archive extraction or executable payloads are performed.
class Ps4InstalledAddonSource final : public game::IInstalledAddonSource {
public:
    explicit Ps4InstalledAddonSource(std::string user_data_root);
    bool list_installed(std::vector<game::AddonManifest>& manifests,
                        std::string* error) override;
private:
    std::string root_;
};

} } // namespace sandbox::platform
