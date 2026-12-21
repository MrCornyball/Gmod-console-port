#include "sandbox_registry.hpp"

#include <cmath>
#include <cstring>

namespace sandbox { namespace game {
namespace {

bool valid_category(SpawnCategory category) {
    return category >= SpawnCategory::Props && category <= SpawnCategory::Addons;
}

bool contains_case_insensitive(const std::string& value, const std::string& query) {
    if (query.empty()) return true;
    if (query.size() > value.size()) return false;
    for (std::size_t i = 0; i + query.size() <= value.size(); ++i) {
        std::size_t j = 0;
        for (; j < query.size(); ++j) {
            const unsigned char a = static_cast<unsigned char>(value[i + j]);
            const unsigned char b = static_cast<unsigned char>(query[j]);
            const char lower_a = static_cast<char>(a >= 'A' && a <= 'Z' ? a + ('a' - 'A') : a);
            const char lower_b = static_cast<char>(b >= 'A' && b <= 'Z' ? b + ('a' - 'A') : b);
            if (lower_a != lower_b) break;
        }
        if (j == query.size()) return true;
    }
    return false;
}

void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}

} // namespace

bool is_valid_spawnable_id(const std::string& id) {
    if (id.empty() || id.size() > 96) return false;
    for (unsigned char c : id) {
        const bool valid = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                           c == '_' || c == '-' || c == '.';
        if (!valid) return false;
    }
    return id[0] != '.' && id[0] != '-' && id[0] != '_';
}

bool is_safe_asset_path(const std::string& path) {
    if (path.empty() || path.size() > 240 || path.back() == '/' || path[0] == '/' || path[0] == '\\')
        return false;
    if (path.find('\\') != std::string::npos || path.find(':') != std::string::npos)
        return false;
    std::size_t start = 0;
    while (start < path.size()) {
        const std::size_t end = path.find('/', start);
        const std::string part = path.substr(start, end == std::string::npos ? end : end - start);
        if (part.empty() || part == "." || part == "..") return false;
        for (unsigned char c : part) {
            if (c < 0x20 || c == 0x7f) return false;
        }
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return true;
}

bool SandboxRegistry::add(const SpawnableDefinition& definition, std::string* error) {
    if (!is_valid_spawnable_id(definition.id)) {
        set_error(error, "spawnable ID must use lowercase letters, digits, dot, dash or underscore");
        return false;
    }
    if (definition.name.empty() || definition.name.size() > 128) {
        set_error(error, "spawnable name must contain 1 to 128 characters");
        return false;
    }
    if (definition.subcategory.size() > 64) {
        set_error(error, "spawnable subcategory must be 64 characters or fewer");
        return false;
    }
    for (unsigned char c : definition.subcategory) {
        if (c < 0x20 || c == 0x7f) {
            set_error(error, "spawnable subcategory contains a control character");
            return false;
        }
    }
    if (!valid_category(definition.category)) {
        set_error(error, "spawnable category is invalid");
        return false;
    }
    if (!definition.model_path.empty() && !is_safe_asset_path(definition.model_path)) {
        set_error(error, "model path is not a safe relative asset path");
        return false;
    }
    if (!std::isfinite(definition.spawn_offset.x) ||
        !std::isfinite(definition.spawn_offset.y) ||
        !std::isfinite(definition.spawn_offset.z)) {
        set_error(error, "spawn offset must contain finite coordinates");
        return false;
    }
    if (find(definition.id)) {
        set_error(error, "spawnable ID is already registered");
        return false;
    }
    entries_.push_back(definition);
    if (error) error->clear();
    return true;
}

const SpawnableDefinition* SandboxRegistry::find(const std::string& id) const {
    for (const SpawnableDefinition& entry : entries_)
        if (entry.id == id) return &entry;
    return nullptr;
}

const SpawnableDefinition* SandboxRegistry::at(std::size_t index) const {
    return index < entries_.size() ? &entries_[index] : nullptr;
}

std::size_t SandboxRegistry::collect(SpawnCategory category, const std::string& search,
                                     std::vector<std::size_t>& results,
                                     bool enabled_only,
                                     const std::string& subcategory) const {
    results.clear();
    if (!valid_category(category)) return 0;
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        const SpawnableDefinition& entry = entries_[i];
        if (entry.category != category || (enabled_only && !entry.enabled)) continue;
        if (!subcategory.empty() && entry.subcategory != subcategory) continue;
        if (contains_case_insensitive(entry.name, search) ||
            contains_case_insensitive(entry.id, search) ||
            contains_case_insensitive(entry.description, search))
            results.push_back(i);
    }
    return results.size();
}

} }
