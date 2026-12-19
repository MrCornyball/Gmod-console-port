#include "spawn_menu_controller.hpp"

namespace sandbox { namespace game {

SpawnMenuController::SpawnMenuController(SpawnMenuModel& model, SpawnService& spawner,
                                         AddonCatalogController* addon_catalog)
    : model_(model), spawner_(spawner), addon_catalog_(addon_catalog) {}

bool SpawnMenuController::rising_edge(bool down, bool& previous) {
    const bool pressed = down && !previous;
    previous = down;
    return pressed;
}

void SpawnMenuController::change_category(int direction) {
    int category = static_cast<int>(model_.category());
    category = (category + direction + 5) % 5;
    model_.set_category(static_cast<SpawnCategory>(category));
    selected_index_ = 0;
    if (addon_catalog_) addon_catalog_->reset_selection();
}

void SpawnMenuController::reset_selection() { selected_index_ = 0; }

const SpawnableDefinition* SpawnMenuController::selected() const {
    return model_.result_at(selected_index_);
}

const AddonCatalogItem* SpawnMenuController::selected_addon() const {
    return addon_catalog_ && model_.category() == SpawnCategory::Addons
        ? addon_catalog_->selected() : nullptr;
}

std::size_t SpawnMenuController::addon_selected_index() const {
    return addon_catalog_ ? addon_catalog_->selected_index() : 0;
}

std::size_t SpawnMenuController::addon_visible_start(std::size_t visible_count) const {
    return addon_catalog_ ? addon_catalog_->visible_start(visible_count) : 0;
}

SpawnMenuUpdate SpawnMenuController::update(const SpawnMenuInput& input,
                                             const SpawnVector3& eye,
                                             const SpawnVector3& forward,
                                             float spawn_distance) {
    SpawnMenuUpdate result;
    const bool toggle = rising_edge(input.toggle, previous_toggle_);
    const bool up = rising_edge(input.up, previous_up_);
    const bool down = rising_edge(input.down, previous_down_);
    const bool previous_category = rising_edge(input.previous_category, previous_prev_category_);
    const bool next_category = rising_edge(input.next_category, previous_next_category_);
    const bool confirm = rising_edge(input.confirm, previous_confirm_);
    const bool cancel = rising_edge(input.cancel, previous_cancel_);
    const bool favorite = rising_edge(input.favorite, previous_favorite_);
    const bool import_local = rising_edge(input.import_local, previous_import_);

    if (toggle) {
        open_ = !open_;
        result.opened = open_;
        result.closed = !open_;
        return result;
    }
    if (!open_) {
        if (addon_catalog_) addon_catalog_->update(AddonCatalogInput{});
        return result;
    }
    if (cancel) {
        open_ = false;
        result.closed = true;
        if (addon_catalog_) addon_catalog_->update(AddonCatalogInput{});
        return result;
    }

    if (previous_category || next_category) {
        change_category(previous_category ? -1 : 1);
        result.category_changed = true;
        result.selection_changed = true;
    }

    if (model_.category() == SpawnCategory::Addons && addon_catalog_) {
        AddonCatalogInput addon_input;
        addon_input.up = up;
        addon_input.down = down;
        addon_input.favorite = favorite;
        addon_input.toggle_enabled = confirm;
        
        const AddonCatalogUpdate addon_update = addon_catalog_->update(addon_input);
        result.selection_changed = result.selection_changed || addon_update.selection_changed;
        result.favorite_changed = addon_update.favorite_changed;
        result.addon_enabled_changed = addon_update.enabled_changed;
        result.addon_import_requested = import_local;
        result.addon_import_requested = addon_update.import_requested;
        return result;
    }
    if (addon_catalog_) addon_catalog_->update(AddonCatalogInput{});

    if (!previous_category && !next_category && (up || down)) {
        const std::size_t count = model_.result_count();
        if (count) {
            if (down) selected_index_ = (selected_index_ + 1) % count;
            else selected_index_ = selected_index_ == 0 ? count - 1 : selected_index_ - 1;
            result.selection_changed = true;
        }
    }

    const SpawnableDefinition* item = selected();
    if (favorite && item) {
        model_.toggle_favorite(item->id);
        result.favorite_changed = true;
    }
    if (confirm && item) {
        SpawnResult spawned;
        if (spawner_.spawn(item->id, eye, forward, spawn_distance, spawned)) {
            result.spawn_succeeded = true;
            result.spawned_handle = spawned.handle;
        }
    }
    return result;
}

} }
