#include "../src/game/spawn_menu_controller.hpp"

#include <cassert>

using namespace sandbox::game;

int main() {
    SandboxRegistry registry;
    SpawnableDefinition crate;
    crate.id="props.crate"; crate.name="Crate";
    crate.category=SpawnCategory::Props; crate.model_path="models/props/crate.mdl";
    assert(registry.add(crate));
    SpawnableDefinition barrel;
    barrel.id="props.barrel"; barrel.name="Barrel";
    barrel.category=SpawnCategory::Props; barrel.model_path="models/props/barrel.mdl";
    assert(registry.add(barrel));
    SpawnableDefinition npc;
    npc.id="npc.citizen"; npc.name="Citizen";
    npc.category=SpawnCategory::NPCs; npc.model_path="models/humans/citizen.mdl";
    assert(registry.add(npc));

    class TestWorld : public ISpawnWorld {
    public:
        bool spawn_model(const std::string&,const SpawnVector3& p,SpawnedEntityHandle& h) override {
            last=p; h=++count; return true;
        }
        bool remove_entity(SpawnedEntityHandle) override { return true; }
        int count=0; SpawnVector3 last;
    } world;

    SpawnService service(registry,world);
    SpawnMenuModel model(registry);
    SpawnMenuController menu(model,service);
    SpawnMenuInput input;
    SpawnMenuUpdate update=menu.update(input,{0,0,0},{1,0,0});
    assert(!menu.is_open());

    input.toggle=true;
    update=menu.update(input,{0,0,0},{1,0,0});
    assert(update.opened && menu.is_open());
    input.toggle=false;
    menu.update(input,{0,0,0},{1,0,0});

    input.down=true;
    update=menu.update(input,{0,0,0},{1,0,0});
    assert(update.selection_changed && menu.selected()->id=="props.barrel");
    update=menu.update(input,{0,0,0},{1,0,0});
    assert(!update.selection_changed); // held button does not repeat
    input.down=false;
    menu.update(input,{0,0,0},{1,0,0});

    input.favorite=true;
    update=menu.update(input,{0,0,0},{1,0,0});
    assert(update.favorite_changed && model.is_favorite("props.barrel"));
    input.favorite=false;
    menu.update(input,{0,0,0},{1,0,0});

    input.confirm=true;
    update=menu.update(input,{10,20,30},{1,0,0},100);
    assert(update.spawn_succeeded && update.spawned_handle==1);
    assert(world.count==1 && world.last.x>10);
    input.confirm=false;
    menu.update(input,{0,0,0},{1,0,0});

    input.next_category=true;
    update=menu.update(input,{0,0,0},{1,0,0});
    assert(update.category_changed && model.category()==SpawnCategory::NPCs);
    assert(menu.selected()->id=="npc.citizen");
    input.next_category=false;
    menu.update(input,{0,0,0},{1,0,0});

    // Addons category uses the catalog rather than spawning a world entity.\n    input.next_category=true;\n    update=menu.update(input,{0,0,0},{1,0,0});\n    assert(update.category_changed && model.category()==SpawnCategory::Weapons);\n    input.next_category=false;\n    menu.update(input,{0,0,0},{1,0,0});\n    input.next_category=true;\n    update=menu.update(input,{0,0,0},{1,0,0});\n    assert(update.category_changed && model.category()==SpawnCategory::Tools);\n    input.next_category=false;\n    menu.update(input,{0,0,0},{1,0,0});\n    input.next_category=true;\n    update=menu.update(input,{0,0,0},{1,0,0});\n    assert(update.category_changed && model.category()==SpawnCategory::Addons);\n    input.next_category=false;\n    menu.update(input,{0,0,0},{1,0,0});\n\n    input.cancel=true;
    update=menu.update(input,{0,0,0},{1,0,0});
    assert(update.closed && !menu.is_open());
    input.cancel=false;
    menu.update(input,{0,0,0},{1,0,0});
    input.toggle=true;
    update=menu.update(input,{0,0,0},{1,0,0});
    assert(update.opened);
    return 0;
}
