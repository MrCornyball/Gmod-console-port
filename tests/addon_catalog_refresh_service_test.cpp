#include "../src/game/addon_catalog_refresh_service.hpp"
#include <cassert>
#include <string>

using namespace sandbox::game;

class CatalogSource : public IAddonCatalogSource {
public:
    std::vector<AddonCatalogItem> items;
    bool ok = true;
    bool fetch_catalog(std::vector<AddonCatalogItem>& out, std::string*) override {
        if (!ok) return false;
        out = items;
        return true;
    }
};

static AddonCatalogItem make_item(const std::string& id, const std::string& name) {
    AddonCatalogItem item;
    item.manifest.id = id;
    item.manifest.name = name;
    item.manifest.author = "Community";
    item.manifest.version = "1.0.0";
    item.manifest.game_api_version = 1;
    AddonFileEntry file;
    file.path = "lua/autorun/init.lua";
    file.sha256 = std::string(64, 'a');
    file.size_bytes = 4;
    item.manifest.files.push_back(file);
    item.description = "A community addon";
    item.changelog = "Initial release";
    return item;
}

int main() {
    AddonCatalogModel catalog(1);
    AddonCatalogItem installed = make_item("community.tools", "Old title");
    installed.installed = true;
    assert(catalog.add(installed));
    assert(catalog.set_enabled("community.tools", true));
    assert(catalog.set_favorite("community.tools", true));

    CatalogSource source;
    source.items.push_back(make_item("community.tools", "Updated title"));
    source.items.push_back(make_item("community.props", "Prop pack"));
    AddonCatalogRefreshService refresh(catalog, source);
    std::string error;
    assert(refresh.refresh(&error));
    const AddonCatalogItem* updated = catalog.find("community.tools");
    assert(updated && updated->manifest.name == "Updated title");
    assert(updated->installed && updated->enabled && updated->favorite);
    assert(catalog.find("community.props"));
    assert(catalog.find("community.props")->manifest.name == "Prop pack");

    // A malformed response must not partially replace the live catalog.
    source.items.clear();
    source.items.push_back(make_item("community.valid", "Valid"));
    source.items.push_back(make_item("community.valid", "Duplicate"));
    assert(!refresh.refresh(&error));
    assert(error == "remote catalog contains duplicate addon IDs");
    assert(catalog.find("community.tools")->manifest.name == "Updated title");
    assert(!catalog.find("community.valid"));

    source.ok = false;
    assert(!refresh.refresh(&error));
    assert(catalog.find("community.tools"));
    return 0;
}
