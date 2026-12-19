#include "../src/game/addon_discovery_service.hpp"
#include <cassert>
#include <string>

using namespace sandbox::game;

class InstalledSource : public IInstalledAddonSource {
public:
    std::vector<AddonManifest> manifests;
    bool ok = true;
    bool list_installed(std::vector<AddonManifest>& out, std::string*) override {
        if (!ok) return false;
        out = manifests;
        return true;
    }
};
static AddonManifest make_manifest(const std::string& id) {
    AddonManifest m;
    m.id = id; m.name = id; m.author = "Local"; m.version = "1.0.0";
    AddonFileEntry f; f.path = "lua/autorun/init.lua";
    f.sha256 = std::string(64, 'a'); f.size_bytes = 4;
    m.files.push_back(f);
    return m;
}
int main() {
    AddonCatalogModel catalog(1);
    AddonCatalogItem remote; remote.manifest = make_manifest("community.remote");
    remote.description = "Catalog description";
    assert(catalog.add(remote));
    InstalledSource source;
    source.manifests.push_back(make_manifest("community.local"));
    source.manifests.push_back(make_manifest("community.remote"));
    AddonDiscoveryService discovery(catalog, source);
    std::string error;
    assert(discovery.refresh(&error));
    assert(catalog.find("community.local") && catalog.find("community.local")->installed);
    assert(catalog.find("community.remote")->installed);
    assert(catalog.find("community.remote")->description == "Catalog description");

    source.manifests.clear();
    assert(discovery.refresh(&error));
    assert(!catalog.find("community.local")->installed);
    assert(!catalog.find("community.remote")->installed);

    source.manifests.push_back(make_manifest("community.duplicate"));
    source.manifests.push_back(make_manifest("community.duplicate"));
    assert(!discovery.refresh(&error));
    assert(error == "installed addon directory contains duplicate IDs");

    source.ok = false;
    assert(!discovery.refresh(&error));
    return 0;
}
