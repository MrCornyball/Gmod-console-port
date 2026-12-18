#include "../src/game/sandbox_registry.hpp"

#include <cassert>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

using namespace sandbox::game;

static SpawnableDefinition make_entry(const char* id, const char* name,
                                      SpawnCategory category, const char* model) {
    SpawnableDefinition entry;
    entry.id = id;
    entry.name = name;
    entry.category = category;
    entry.model_path = model;
    return entry;
}

int main() {
    SandboxRegistry registry;
    std::string error;
    assert(registry.add(make_entry("props.wood_crate", "Wooden Crate",
                                   SpawnCategory::Props, "models/props/wood_crate.mdl"), &error));
    assert(registry.add(make_entry("npc.citizen", "Citizen",
                                   SpawnCategory::NPCs, "models/humans/group01/male_07.mdl")));
    assert(registry.add(make_entry("weapon.crowbar", "Crowbar",
                                   SpawnCategory::Weapons, "models/weapons/w_crowbar.mdl")));
    assert(registry.add(make_entry("tool.physics", "Physics Gun",
                                   SpawnCategory::Tools, "models/weapons/w_physics.mdl")));
    assert(registry.add(make_entry("addon.test_prop", "Addon Test Prop",
                                   SpawnCategory::Addons, "models/addons/test.mdl")));

    assert(registry.size() == 5);
    assert(registry.find("npc.citizen") != nullptr);
    assert(registry.find("missing") == nullptr);
    assert(registry.at(0) != nullptr && registry.at(5) == nullptr);

    std::vector<std::size_t> matches;
    assert(registry.collect(SpawnCategory::Props, "CRATE", matches) == 1);
    assert(registry.at(matches[0])->id == "props.wood_crate");
    assert(registry.collect(SpawnCategory::Weapons, "crow", matches) == 1);
    assert(registry.collect(SpawnCategory::NPCs, "weapon", matches) == 0);

    SpawnableDefinition disabled = make_entry("props.hidden", "Hidden Prop",
                                               SpawnCategory::Props, "models/hidden.mdl");
    disabled.enabled = false;
    assert(registry.add(disabled));
    assert(registry.collect(SpawnCategory::Props, "", matches) == 1);
    assert(registry.collect(SpawnCategory::Props, "", matches, false) == 2);

    assert(!registry.add(disabled, &error));
    assert(!error.empty());
    assert(!registry.add(make_entry("../escape", "Bad", SpawnCategory::Props, "")));
    assert(!registry.add(make_entry("bad id", "Bad", SpawnCategory::Props, "")));
    assert(!registry.add(make_entry("props.badpath", "Bad", SpawnCategory::Props, "../outside.mdl")));
    assert(!registry.add(make_entry("props.absolute", "Bad", SpawnCategory::Props, "/system/file")));
    assert(!registry.add(make_entry("props.backslash", "Bad", SpawnCategory::Props, "models\\..\\file")));
    SpawnableDefinition nan_entry = make_entry("props.nan", "Bad", SpawnCategory::Props, "");
    nan_entry.spawn_offset.x = std::numeric_limits<float>::quiet_NaN();
    assert(!registry.add(nan_entry));

    assert(is_valid_spawnable_id("addon.author.item-01"));
    assert(!is_valid_spawnable_id(".hidden"));
    assert(is_safe_asset_path("models/props/crate.mdl"));
    assert(!is_safe_asset_path("models//crate.mdl"));
    assert(!is_safe_asset_path("models/../crate.mdl"));
    registry.clear();
    assert(registry.size() == 0);
    return 0;
}
