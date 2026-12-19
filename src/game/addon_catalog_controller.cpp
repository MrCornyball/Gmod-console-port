#include "addon_catalog_controller.hpp"

namespace sandbox { namespace game {

AddonCatalogController::AddonCatalogController(AddonCatalogModel& catalog)
    : catalog_(catalog) {}

bool AddonCatalogController::rising_edge(bool down, bool& previous) {
    const bool pressed = down && !previous;
    previous = down;
    return pressed;
}

std::size_t AddonCatalogController::visible_start(std::size_t visible_count) const {
    const std::size_t count = catalog_.result_count();
    if (visible_count == 0 || count <= visible_count || selected_index_ < visible_count)
        return 0;
    const std::size_t start = selected_index_ - visible_count + 1;
    return start > count - visible_count ? count - visible_count : start;
}

const AddonCatalogItem* AddonCatalogController::selected() const {
    return catalog_.result_at(selected_index_);
}

AddonCatalogUpdate AddonCatalogController::update(const AddonCatalogInput& input) {
    AddonCatalogUpdate result;
    const bool up = rising_edge(input.up, previous_up_);
    const bool down = rising_edge(input.down, previous_down_);
    const bool favorite = rising_edge(input.favorite, previous_favorite_);
    const bool toggle = rising_edge(input.toggle_enabled, previous_toggle_enabled_);

    const std::size_t count = catalog_.result_count();
    if (count == 0) {
        selected_index_ = 0;
        if (favorite || toggle) result.action_rejected = true;
        return result;
    }

    if (selected_index_ >= count) selected_index_ = count - 1;
    if (up || down) {
        if (down) selected_index_ = (selected_index_ + 1) % count;
        else selected_index_ = selected_index_ == 0 ? count - 1 : selected_index_ - 1;
        result.selection_changed = true;
    }

    const AddonCatalogItem* item = selected();
    if (!item) return result;
    if (favorite) {
        result.favorite_changed =
            catalog_.set_favorite(item->manifest.id, !item->favorite);
    }
    if (toggle) {
        if (!item->installed || !item->compatible) {
            result.action_rejected = true;
        } else {
            result.enabled_changed =
                catalog_.set_enabled(item->manifest.id, !item->enabled);
            if (!result.enabled_changed) result.action_rejected = true;
        }
    }
    return result;
}

} } // namespace sandbox::game
