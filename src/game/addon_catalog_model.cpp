#include "addon_catalog_model.hpp"

#include <algorithm>
#include <cctype>
#include <limits>
#include <utility>

namespace sandbox { namespace game {
namespace {

void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}

std::string lowercase(const std::string& value) {
    std::string result = value;
    std::transform(result.begin(), result.end(), result.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

bool contains(const std::string& value, const std::string& query) {
    return lowercase(value).find(query) != std::string::npos;
}

} // namespace

AddonCatalogModel::AddonCatalogModel(std::uint32_t supported_api_version)
    : supported_api_version_(supported_api_version) {}

bool AddonCatalogModel::add(AddonCatalogItem item, std::string* error) {
    if (error) error->clear();
    // Validate package metadata independently of API compatibility so the
    // browser can display incompatible addons without offering installation.
    if (!validate_addon_manifest(item.manifest, item.manifest.game_api_version, error))
        return false;
    if (item.description.size() > 2048 || item.changelog.size() > 8192) {
        set_error(error, "addon catalog text exceeds its size limit");
        return false;
    }
    if (item.package_size_bytes == 0) {
        for (const AddonFileEntry& file : item.manifest.files) {
            if (item.package_size_bytes >
                std::numeric_limits<std::uint64_t>::max() - file.size_bytes) {
                set_error(error, "addon package size overflow");
                return false;
            }
            item.package_size_bytes += file.size_bytes;
        }
    }
    if (item.package_size_bytes > kAddonMaxPackageBytes) {
        set_error(error, "addon package exceeds the catalog size limit");
        return false;
    }
    if (find(item.manifest.id)) {
        set_error(error, "duplicate addon catalog ID");
        return false;
    }
    item.compatible = item.manifest.game_api_version == supported_api_version_;
    if (!item.installed) item.enabled = false;
    items_.push_back(std::move(item));
    return true;
}

bool AddonCatalogModel::upsert_remote(AddonCatalogItem item, std::string* error) {
    if (error) error->clear();
    AddonCatalogModel validation(supported_api_version_);
    if (!validation.add(item, error)) return false;
    const AddonCatalogItem* previous = find(item.manifest.id);
    if (previous) {
        item.installed = previous->installed;
        item.enabled = previous->enabled && item.manifest.game_api_version == supported_api_version_;
        item.favorite = previous->favorite;
        remove(item.manifest.id);
    }
    return add(std::move(item), error);
}

bool AddonCatalogModel::remove(const std::string& addon_id) {
    for (std::vector<AddonCatalogItem>::iterator it = items_.begin();
         it != items_.end(); ++it) {
        if (it->manifest.id == addon_id) {
            items_.erase(it);
            return true;
        }
    }
    return false;
}

bool AddonCatalogModel::set_installed(const std::string& addon_id, bool installed) {
    for (AddonCatalogItem& item : items_) {
        if (item.manifest.id != addon_id) continue;
        item.installed = installed;
        if (!installed) item.enabled = false;
        return true;
    }
    return false;
}

bool AddonCatalogModel::set_enabled(const std::string& addon_id, bool enabled) {
    for (AddonCatalogItem& item : items_) {
        if (item.manifest.id != addon_id) continue;
        if (enabled && (!item.installed || !item.compatible)) return false;
        item.enabled = enabled;
        return true;
    }
    return false;
}

bool AddonCatalogModel::set_favorite(const std::string& addon_id, bool favorite) {
    for (AddonCatalogItem& item : items_) {
        if (item.manifest.id != addon_id) continue;
        item.favorite = favorite;
        return true;
    }
    return false;
}

void AddonCatalogModel::set_search(const std::string& query) {
    search_ = lowercase(query);
}

bool AddonCatalogModel::matches(const AddonCatalogItem& item) const {
    if (search_.empty()) return true;
    return contains(item.manifest.name, search_) ||
           contains(item.manifest.id, search_) ||
           contains(item.manifest.author, search_) ||
           contains(item.description, search_);
}

std::size_t AddonCatalogModel::result_count() const {
    std::size_t count = 0;
    for (const AddonCatalogItem& item : items_)
        if (matches(item)) ++count;
    return count;
}

const AddonCatalogItem* AddonCatalogModel::at(std::size_t index) const {
    return index < items_.size() ? &items_[index] : nullptr;
}

const AddonCatalogItem* AddonCatalogModel::result_at(std::size_t index) const {
    for (const AddonCatalogItem& item : items_) {
        if (!matches(item)) continue;
        if (index == 0) return &item;
        --index;
    }
    return nullptr;
}

const AddonCatalogItem* AddonCatalogModel::find(const std::string& addon_id) const {
    for (const AddonCatalogItem& item : items_)
        if (item.manifest.id == addon_id) return &item;
    return nullptr;
}

} } // namespace sandbox::game
