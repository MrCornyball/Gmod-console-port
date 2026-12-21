#pragma once

#include "sandbox_registry.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace sandbox { namespace game {

class SpawnMenuModel {
public:
    explicit SpawnMenuModel(const SandboxRegistry& registry);

    void set_category(SpawnCategory category);
    SpawnCategory category() const { return category_; }
    void set_search(const std::string& search);
    void set_subcategory(const std::string& subcategory);
    const std::string& subcategory() const { return subcategory_; }
    std::size_t subcategory_count() const;
    const std::string* subcategory_at(std::size_t index) const;
    const std::string& search() const { return search_; }
    void refresh();

    std::size_t result_count() const { return results_.size(); }
    const SpawnableDefinition* result_at(std::size_t visible_index) const;
    bool toggle_favorite(const std::string& id);
    bool is_favorite(const std::string& id) const;
    std::size_t favorite_count() const { return favorites_.size(); }

private:
    const SandboxRegistry& registry_;
    SpawnCategory category_ = SpawnCategory::Props;
    std::string search_;
    std::string subcategory_;
    std::vector<std::size_t> results_;
    std::vector<std::string> subcategories_;
    std::vector<std::string> favorites_;
};

} }
