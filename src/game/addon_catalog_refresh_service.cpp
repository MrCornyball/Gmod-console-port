#include "addon_catalog_refresh_service.hpp"

#include <set>

namespace sandbox { namespace game {
namespace {
void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}
} // namespace

AddonCatalogRefreshService::AddonCatalogRefreshService(
    AddonCatalogModel& catalog, IAddonCatalogSource& source)
    : catalog_(catalog), source_(source) {}

bool AddonCatalogRefreshService::refresh(std::string* error) {
    if (error) error->clear();
    std::vector<AddonCatalogItem> fetched;
    std::string source_error;
    if (!source_.fetch_catalog(fetched, &source_error)) {
        if (error) *error = source_error.empty()
            ? "could not retrieve addon catalog" : source_error;
        return false;
    }

    // Validate the complete response before mutating the live catalog.
    AddonCatalogModel staged(1);
    std::set<std::string> ids;
    for (const AddonCatalogItem& item : fetched) {
        if (!ids.insert(item.manifest.id).second) {
            set_error(error, "remote catalog contains duplicate addon IDs");
            return false;
        }
        if (!staged.add(item, error)) return false;
    }

    for (AddonCatalogItem& item : fetched) {
        if (!catalog_.upsert_remote(item, error)) {
            // All entries were validated above; this is a defensive guard.
            return false;
        }
    }
    return true;
}

} } // namespace sandbox::game
