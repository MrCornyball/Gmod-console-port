#pragma once

#include "addon_catalog_model.hpp"
#include "addon_installer.hpp"

namespace sandbox { namespace game {

// Transport adapter only. Implementations must enforce HTTPS, bounded response
// sizes, timeouts, and certificate validation before returning package data.
class IAddonPackageSource {
public:
    virtual ~IAddonPackageSource() = default;
    virtual bool fetch(const std::string& addon_id, const std::string& version,
                       AddonManifest& manifest,
                       std::vector<AddonPayload>& payloads,
                       std::string* error) = 0;
};

class AddonDownloadService {
public:
    AddonDownloadService(AddonCatalogModel& catalog, IAddonPackageSource& source,
                         AddonInstaller& installer);
    bool install(const std::string& addon_id, std::string* error = nullptr);
private:
    AddonCatalogModel& catalog_;
    IAddonPackageSource& source_;
    AddonInstaller& installer_;
};

} } // namespace sandbox::game
