#include "spawn_menu_model.hpp"

#include <algorithm>

namespace sandbox { namespace game {

SpawnMenuModel::SpawnMenuModel(const SandboxRegistry& registry) : registry_(registry) {
    refresh();
}

void SpawnMenuModel::set_category(SpawnCategory category) {
    category_ = category;
    refresh();
}

void SpawnMenuModel::set_search(const std::string& search) {
    search_ = search;
    refresh();
}

void SpawnMenuModel::refresh() {
    registry_.collect(category_, search_, results_);
}

const SpawnableDefinition* SpawnMenuModel::result_at(std::size_t visible_index) const {
    if (visible_index >= results_.size()) return nullptr;
    return registry_.at(results_[visible_index]);
}

bool SpawnMenuModel::toggle_favorite(const std::string& id) {
    if (!registry_.find(id)) return false;
    const auto found = std::find(favorites_.begin(), favorites_.end(), id);
    if (found != favorites_.end()) {
        favorites_.erase(found);
        return false;
    }
    favorites_.push_back(id);
    return true;
}

bool SpawnMenuModel::is_favorite(const std::string& id) const {
    return std::find(favorites_.begin(), favorites_.end(), id) != favorites_.end();
}

} }
