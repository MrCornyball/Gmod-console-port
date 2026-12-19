#pragma once

#include "addon_catalog_model.hpp"

#include <cstddef>

namespace sandbox { namespace game {

struct AddonCatalogInput {
    bool up = false;
    bool down = false;
    bool favorite = false;
    bool toggle_enabled = false;
};

struct AddonCatalogUpdate {
    bool selection_changed = false;
    bool favorite_changed = false;
    bool enabled_changed = false;
    bool action_rejected = false;
};

class AddonCatalogController {
public:
    explicit AddonCatalogController(AddonCatalogModel& catalog);

    AddonCatalogUpdate update(const AddonCatalogInput& input);
    void reset_selection() { selected_index_ = 0; }
    std::size_t selected_index() const { return selected_index_; }
    std::size_t visible_start(std::size_t visible_count) const;
    const AddonCatalogItem* selected() const;

private:
    static bool rising_edge(bool down, bool& previous);

    AddonCatalogModel& catalog_;
    std::size_t selected_index_ = 0;
    bool previous_up_ = false;
    bool previous_down_ = false;
    bool previous_favorite_ = false;
    bool previous_toggle_enabled_ = false;
};

} } // namespace sandbox::game
