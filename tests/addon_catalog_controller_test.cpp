#include "../src/game/addon_catalog_controller.hpp"

#include <cassert>
#include <string>

using namespace sandbox::game;

static AddonCatalogItem make_item(const char* id, const char* name,
                                  std::uint32_t api = 1) {
    AddonCatalogItem item;
    item.manifest.id = id;
    item.manifest.name = name;
    item.manifest.author = "Tester";
    item.manifest.version = "1.0.0";
    item.manifest.game_api_version = api;
    AddonFileEntry file;
    file.path = "lua/autorun/test.lua";
    file.sha256 = std::string(64, 'b');
    file.size_bytes = 64;
    item.manifest.files.push_back(file);
    return item;
}

int main() {
    AddonCatalogModel catalog(1);
    AddonCatalogItem installed = make_item("props.installed", "Installed");
    installed.installed = true;
    assert(catalog.add(installed));
    assert(catalog.add(make_item("props.remote", "Remote")));
    assert(catalog.add(make_item("props.old", "Old API", 2)));
    assert(catalog.add(make_item("props.four", "Fourth")));
    assert(catalog.add(make_item("props.five", "Fifth")));

    AddonCatalogController controller(catalog);
    assert(controller.selected());
    assert(controller.selected()->manifest.id == "props.installed");

    AddonCatalogInput input;
    input.toggle_enabled = true;
    AddonCatalogUpdate update = controller.update(input);
    assert(update.enabled_changed);
    assert(catalog.find("props.installed")->enabled);
    controller.update(input); // held button must not repeat
    assert(catalog.find("props.installed")->enabled);

    input.toggle_enabled = false;
    controller.update(input);
    input.favorite = true;
    update = controller.update(input);
    assert(update.favorite_changed);
    assert(catalog.find("props.installed")->favorite);

    input.favorite = false;
    input.down = true;
    update = controller.update(input);
    assert(update.selection_changed);
    assert(controller.selected()->manifest.id == "props.remote");
    input.down = false;
    controller.update(input);
    input.toggle_enabled = true;
    update = controller.update(input);
    assert(update.action_rejected);
    assert(!catalog.find("props.remote")->enabled);

    input.toggle_enabled = false;
    input.down = false;
    controller.update(input);
    input.down = true;
    controller.update(input);
    assert(controller.selected()->manifest.id == "props.old");
    input.down = false;
    controller.update(input);
    input.toggle_enabled = true;
    update = controller.update(input);
    assert(update.action_rejected);
    assert(!catalog.find("props.old")->enabled);

    input.toggle_enabled = false;
    input.down = true;
    controller.update(input);
    assert(controller.selected_index() == 3);
    assert(controller.visible_start(3) == 1);
    input.down = false;
    controller.update(input);
    input.down = true;
    controller.update(input);
    assert(controller.selected_index() == 4);
    assert(controller.visible_start(3) == 2);

    catalog.set_search("no results");
    controller.reset_selection();
    assert(controller.selected() == nullptr);
    input.toggle_enabled = false;
    controller.update(input);
    input.toggle_enabled = true;
    update = controller.update(input);
    assert(update.action_rejected);
    return 0;
}
