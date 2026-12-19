#pragma once

#include "addon_manifest.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace sandbox { namespace game {

struct AddonCatalogItem {
    AddonManifest manifest;
    std::string description;
    std::string changelog;
    std::uint64_t package_size_bytes = 0;
    bool compatible = false;
    bool installed = false;
    bool enabled = false;
    bool favorite = false;
};

class AddonCatalogModel {
public:
    explicit AddonCatalogModel(std::uint32_t supported_api_version);

    bool add(AddonCatalogItem item, std::string* error = nullptr);
    // Replace catalog metadata while retaining user-owned installation settings.
    bool upsert_remote(AddonCatalogItem item, std::string* error = nullptr);
    bool remove(const std::string& addon_id);
    bool set_installed(const std::string& addon_id, bool installed);
    bool set_enabled(const std::string& addon_id, bool enabled);
    bool set_favorite(const std::string& addon_id, bool favorite);
    void set_search(const std::string& query);

    std::size_t size() const { return items_.size(); }
    std::size_t result_count() const;
    const AddonCatalogItem* at(std::size_t index) const;
    const AddonCatalogItem* result_at(std::size_t index) const;
    const AddonCatalogItem* find(const std::string& addon_id) const;

private:
    bool matches(const AddonCatalogItem& item) const;

    std::uint32_t supported_api_version_;
    std::string search_;
    std::vector<AddonCatalogItem> items_;
};

} } // namespace sandbox::game
