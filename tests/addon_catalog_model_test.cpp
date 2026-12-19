#include "../src/game/addon_catalog_model.hpp"

#include <cassert>
#include <string>

using namespace sandbox::game;

static AddonCatalogItem make_item(const char* id, const char* name,
                                  std::uint32_t api = 1) {
    AddonCatalogItem item;
    item.manifest.id = id;
    item.manifest.name = name;
    item.manifest.author = "Community";
    item.manifest.version = "1.0.0";
    item.manifest.game_api_version = api;
    AddonFileEntry file;
    file.path = "lua/autorun/init.lua";
    file.sha256 = std::string(64, 'a');
    file.size_bytes = 128;
    item.manifest.files.push_back(file);
    item.description = "Sandbox content";
    item.changelog = "Initial release";
    return item;
}

int main() {
    AddonCatalogModel catalog(1);
    std::string error;
    AddonCatalogItem compatible = make_item("props.test_pack", "Test Props");
    assert(catalog.add(compatible, &error));
    assert(error.empty());
    assert(catalog.size() == 1);
    const AddonCatalogItem* found = catalog.find("props.test_pack");
    assert(found && found->compatible && !found->installed && !found->enabled);
    assert(found->package_size_bytes == 128);

    AddonCatalogItem incompatible = make_item("tools.old_pack", "Old Tools", 2);
    assert(catalog.add(incompatible, &error));
    found = catalog.find("tools.old_pack");
    assert(found && !found->compatible);
    assert(!catalog.set_enabled("tools.old_pack", true));

    assert(catalog.set_installed("props.test_pack", true));
    assert(catalog.set_enabled("props.test_pack", true));
    assert(catalog.find("props.test_pack")->enabled);
    assert(catalog.set_favorite("props.test_pack", true));
    assert(catalog.find("props.test_pack")->favorite);
    assert(catalog.set_installed("props.test_pack", false));
    assert(!catalog.find("props.test_pack")->enabled);

    catalog.set_search("COMMUNITY");
    assert(catalog.result_count() == 2);
    catalog.set_search("old");
    assert(catalog.result_count() == 1);
    assert(catalog.result_at(0)->manifest.id == "tools.old_pack");
    assert(catalog.result_at(1) == nullptr);
    catalog.set_search("not found");
    assert(catalog.result_count() == 0);

    assert(!catalog.add(compatible, &error));
    assert(error == "duplicate addon catalog ID");

    AddonCatalogItem invalid = make_item("invalid", "Invalid");
    invalid.manifest.files[0].path = "../escape.lua";
    assert(!catalog.add(invalid, &error));
    assert(!catalog.remove("missing"));
    assert(catalog.remove("tools.old_pack"));
    assert(catalog.find("tools.old_pack") == nullptr);
    return 0;
}
