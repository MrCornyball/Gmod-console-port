#pragma once

#include "addon_catalog_model.hpp"

namespace sandbox { namespace game {

// Implementations must use HTTPS with certificate validation, bounded response
// bodies, request timeouts, and strict parsing before returning catalog items.
class IAddonCatalogSource {
public:
    virtual ~IAddonCatalogSource() = default;
    virtual bool fetch_catalog(std::vector<AddonCatalogItem>& items,
                               std::string* error) = 0;
};

class AddonCatalogRefreshService {
public:
    AddonCatalogRefreshService(AddonCatalogModel& catalog,
                               IAddonCatalogSource& source);
    bool refresh(std::string* error = nullptr);
private:
    AddonCatalogModel& catalog_;
    IAddonCatalogSource& source_;
};

} } // namespace sandbox::game
