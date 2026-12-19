#pragma once

#include "addon_catalog_model.hpp"

namespace sandbox { namespace game {

// Platform adapter scans the user-data addon directory and parses each
// manifest. It must ignore symlinks/traversal and cap manifest/file sizes.
class IInstalledAddonSource {
public:
    virtual ~IInstalledAddonSource() = default;
    virtual bool list_installed(std::vector<AddonManifest>& manifests,
                                std::string* error) = 0;
};

class AddonDiscoveryService {
public:
    AddonDiscoveryService(AddonCatalogModel& catalog, IInstalledAddonSource& source);
    bool refresh(std::string* error = nullptr);
private:
    AddonCatalogModel& catalog_;
    IInstalledAddonSource& source_;
};

} } // namespace sandbox::game
