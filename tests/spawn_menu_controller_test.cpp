#include "../src/game/spawn_menu_controller.hpp"

#include <cassert>

using namespace sandbox::game;

int main() {
    SandboxRegistry registry;
    SpawnableDefinition crate;
    crate.id="props.crate"; crate.name="Crate";
    crate.category=SpawnCategory::Props; crate.model_path="models/props/crate.mdl"; crate.subcategory="Furniture";
    assert(registry.add(crate));
    SpawnableDefinition barrel;
    barrel.id="props.barrel"; barrel.name="Barrel";
    barrel.category=SpawnCategory::Props; barrel.model_path="models/props/barrel.mdl"; barrel.subcategory="Decoration";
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

    input.next_subcategory=true;
    update=menu.update(input,{0,0,0},{1,0,0});
    assert(update.selection_changed);
    assert(model.subcategory()=="Decoration" && model.result_count()==1);
    input.next_subcategory=false;
    menu.update(input,{0,0,0},{1,0,0});
    input.previous_subcategory=true;
    update=menu.update(input,{0,0,0},{1,0,0});
    assert(update.selection_changed);
    assert(model.subcategory()=="Furniture" && model.result_count()==1);
    input.previous_subcategory=false;
    menu.update(input,{0,0,0},{1,0,0});
    model.set_subcategory("");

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

    // Addons category uses the catalog rather than spawning a world entity.
    model.set_category(SpawnCategory::Props);
    AddonCatalogModel catalog(1);
    AddonCatalogItem addon;
    addon.manifest.id = "props.community_pack";
    addon.manifest.name = "Community Pack";
    addon.manifest.author = "Test Author";
    addon.manifest.version = "1.0.0";
    addon.manifest.files.push_back({"lua/autorun/init.lua", std::string(64, 'a'), 64});
    addon.installed = true;
    assert(catalog.add(addon));
    AddonCatalogController addon_controller(catalog);
    SpawnMenuController addon_menu(model, service, &addon_controller);
    input.toggle = true;
    addon_menu.update(input, {0,0,0}, {1,0,0});
    input.toggle = false;
    addon_menu.update(input, {0,0,0}, {1,0,0});
    input.next_category = true;
    update = addon_menu.update(input, {0,0,0}, {1,0,0});
    assert(update.category_changed && model.category() == SpawnCategory::NPCs);
    input.next_category = false;
    addon_menu.update(input, {0,0,0}, {1,0,0});
    input.next_category = true;
    addon_menu.update(input, {0,0,0}, {1,0,0});
    input.next_category = false;
    addon_menu.update(input, {0,0,0}, {1,0,0});
    input.next_category = true;
    addon_menu.update(input, {0,0,0}, {1,0,0});
    input.next_category = false;
    addon_menu.update(input, {0,0,0}, {1,0,0});
    input.next_category = true;
    update = addon_menu.update(input, {0,0,0}, {1,0,0});
    assert(update.category_changed && model.category() == SpawnCategory::Addons);
    input.next_category = false;
    addon_menu.update(input, {0,0,0}, {1,0,0});
    assert(addon_menu.selected_addon() != nullptr);
    input.confirm = true;
    update = addon_menu.update(input, {0,0,0}, {1,0,0});
    assert(!update.spawn_succeeded);
    assert(catalog.find("props.community_pack")->enabled);
    input.confirm = false;
    addon_menu.update(input, {0,0,0}, {1,0,0});
    input.favorite = true;
    update = addon_menu.update(input, {0,0,0}, {1,0,0});
    assert(update.favorite_changed);
    assert(catalog.find("props.community_pack")->favorite);
    input.favorite = false;
    addon_menu.update(input, {0,0,0}, {1,0,0});
    input.import_local = true;
    update = addon_menu.update(input, {0,0,0}, {1,0,0});
    assert(update.addon_import_requested);
    update = addon_menu.update(input, {0,0,0}, {1,0,0});
    assert(!update.addon_import_requested); // held Square does not repeat
    input.import_local = false;
    addon_menu.update(input, {0,0,0}, {1,0,0});

    input.cancel=true;
    update=menu.update(input,{0,0,0},{1,0,0});
    assert(update.closed && !menu.is_open());
    input.cancel=false;
    menu.update(input,{0,0,0},{1,0,0});
    input.toggle=true;
    update=menu.update(input,{0,0,0},{1,0,0});
    assert(update.opened);
    return 0;
}
