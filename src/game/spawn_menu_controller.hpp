#pragma once

#include "spawn_menu_model.hpp"
#include "spawn_service.hpp"
#include "addon_catalog_controller.hpp"

namespace sandbox { namespace game {

struct SpawnMenuInput {
    bool toggle = false;
    bool up = false;
    bool down = false;
    bool previous_category = false;
    bool next_category = false;
    bool previous_subcategory = false;
    bool next_subcategory = false;
    bool confirm = false;
    bool cancel = false;
    bool favorite = false;
    bool import_local = false;
};

struct SpawnMenuUpdate {
    bool opened = false;
    bool closed = false;
    bool selection_changed = false;
    bool category_changed = false;
    bool favorite_changed = false;
    bool addon_enabled_changed = false;
    bool addon_import_requested = false;
    bool spawn_succeeded = false;
    SpawnedEntityHandle spawned_handle = 0;
};

class SpawnMenuController {
public:
    SpawnMenuController(SpawnMenuModel& model, SpawnService& spawner,
                        AddonCatalogController* addon_catalog = nullptr);

    SpawnMenuUpdate update(const SpawnMenuInput& input,
                           const SpawnVector3& eye_position,
                           const SpawnVector3& forward,
                           float spawn_distance = 96.0f);

    bool is_open() const { return open_; }
    std::size_t selected_index() const { return selected_index_; }
    const SpawnableDefinition* selected() const;
    const AddonCatalogItem* selected_addon() const;
    std::size_t addon_selected_index() const;
    std::size_t addon_visible_start(std::size_t visible_count) const;
    void reset_selection();

private:
    static bool rising_edge(bool down, bool& previous);
    void change_category(int direction);

    SpawnMenuModel& model_;
    SpawnService& spawner_;
    AddonCatalogController* addon_catalog_;
    bool open_ = false;
    std::size_t selected_index_ = 0;
    bool previous_toggle_ = false;
    bool previous_up_ = false;
    bool previous_down_ = false;
    bool previous_prev_category_ = false;
    bool previous_next_category_ = false;
    bool previous_prev_subcategory_ = false;
    bool previous_next_subcategory_ = false;
    bool previous_confirm_ = false;
    bool previous_cancel_ = false;
    bool previous_favorite_ = false;
    bool previous_import_ = false;
};

} }
