#include "../src/game/spawn_menu_model.hpp"

#include <cassert>

using namespace sandbox::game;

int main() {
    SandboxRegistry registry;
    SpawnableDefinition crate;
    crate.id = "props.crate";
    crate.name = "Wooden Crate";
    crate.category = SpawnCategory::Props;
    crate.model_path = "models/props/crate.mdl";
    crate.subcategory = "Decoration";
    assert(registry.add(crate));

    SpawnableDefinition barrel;
    barrel.id = "props.barrel";
    barrel.name = "Oil Barrel";
    barrel.category = SpawnCategory::Props;
    barrel.model_path = "models/props/barrel.mdl";
    barrel.subcategory = "Furniture";
    assert(registry.add(barrel));

    SpawnableDefinition citizen;
    citizen.id = "npc.citizen";
    citizen.name = "Citizen";
    citizen.category = SpawnCategory::NPCs;
    citizen.model_path = "models/humans/citizen.mdl";
    assert(registry.add(citizen));

    SpawnMenuModel menu(registry);
    assert(menu.category() == SpawnCategory::Props);
    assert(menu.result_count() == 2);
    assert(menu.result_at(0)->id == "props.crate");
    assert(menu.result_at(2) == nullptr);
    assert(menu.subcategory_count() == 2);
    assert(menu.subcategory_at(0) && *menu.subcategory_at(0) == "Decoration");
    menu.set_subcategory("Furniture");
    assert(menu.result_count() == 1 && menu.result_at(0)->id == "props.barrel");
    menu.set_subcategory("");
    assert(menu.result_count() == 2);

    menu.set_search("OIL");
    assert(menu.result_count() == 1);
    assert(menu.result_at(0)->id == "props.barrel");
    menu.set_category(SpawnCategory::NPCs);
    assert(menu.result_count() == 0);
    menu.set_search("");
    assert(menu.result_count() == 1);
    assert(menu.result_at(0)->id == "npc.citizen");

    assert(!menu.is_favorite("npc.citizen"));
    assert(menu.toggle_favorite("npc.citizen"));
    assert(menu.is_favorite("npc.citizen"));
    assert(menu.favorite_count() == 1);
    assert(!menu.toggle_favorite("npc.citizen"));
    assert(!menu.is_favorite("npc.citizen"));
    assert(!menu.toggle_favorite("missing"));
    return 0;
}
