#include "../src/game/addon_download_service.hpp"
#include <cassert>
#include <functional>
#include <string>

using namespace sandbox::game;

class Verifier : public IAddonHashVerifier {
public:
    bool matches_sha256(const std::string& bytes, const std::string& hash) override {
        return bytes == "data" && hash == std::string(64, 'a');
    }
};
class Storage : public IAddonStorageTransaction {
public:
    bool begin(const std::string&, const std::string&) override { began = true; return true; }
    bool write_file(const std::string&, const std::string&) override { return true; }
    bool commit() override { return true; }
    void rollback() override {}
    bool began = false;
};
class Source : public IAddonPackageSource {
public:
    AddonManifest manifest;
    bool fetch_ok = true;
    bool tamper = false;
    int calls = 0;
    std::function<void()> after_fetch;
    bool fetch(const std::string&, const std::string&, AddonManifest& out,
               std::vector<AddonPayload>& payloads, std::string*) override {
        ++calls;
        if (!fetch_ok) return false;
        out = manifest;
        if (tamper) out.version = "9.9";
        AddonPayload p; p.path = manifest.files[0].path; p.bytes = "data";
        payloads.push_back(p);
        if (after_fetch) after_fetch();
        return true;
    }
};
static AddonManifest make_manifest() {
    AddonManifest m;
    m.id = "community.props"; m.name = "Props"; m.author = "Tester";
    m.version = "1.0.0"; m.game_api_version = 1;
    AddonFileEntry f; f.path = "lua/autorun/init.lua";
    f.sha256 = std::string(64, 'a'); f.size_bytes = 4;
    m.files.push_back(f);
    return m;
}
int main() {
    AddonCatalogModel catalog(1);
    AddonCatalogItem item; item.manifest = make_manifest();
    assert(catalog.add(item));
    Source source; source.manifest = item.manifest;
    Verifier verifier; Storage storage;
    AddonInstaller installer(1, verifier, storage);
    AddonDownloadService service(catalog, source, installer);
    std::string error;
    assert(service.install(item.manifest.id, &error));
    assert(catalog.find(item.manifest.id)->installed && storage.began);
    assert(!service.install(item.manifest.id, &error));

    AddonCatalogModel bad_catalog(1);
    AddonCatalogItem bad_item; bad_item.manifest = make_manifest();
    bad_item.manifest.game_api_version = 2;
    assert(bad_catalog.add(bad_item));
    Source unused; Storage unused_storage;
    AddonInstaller unused_installer(1, verifier, unused_storage);
    AddonDownloadService bad_service(bad_catalog, unused, unused_installer);
    assert(!bad_service.install(bad_item.manifest.id, &error));
    assert(unused.calls == 0);

    AddonCatalogModel tamper_catalog(1);
    AddonCatalogItem tamper_item; tamper_item.manifest = make_manifest();
    assert(tamper_catalog.add(tamper_item));
    Source tampered; tampered.manifest = tamper_item.manifest; tampered.tamper = true;
    Storage tamper_storage;
    AddonInstaller tamper_installer(1, verifier, tamper_storage);
    AddonDownloadService tamper_service(tamper_catalog, tampered, tamper_installer);
    assert(!tamper_service.install(tamper_item.manifest.id, &error));
    assert(!tamper_storage.began);
    assert(!tamper_catalog.find(tamper_item.manifest.id)->installed);

    // A catalog refresh during a fetch must not install an obsolete version.
    AddonCatalogModel changing_catalog(1);
    AddonCatalogItem changing_item; changing_item.manifest = make_manifest();
    assert(changing_catalog.add(changing_item));
    Source changing_source; changing_source.manifest = changing_item.manifest;
    changing_source.after_fetch = [&changing_catalog, changing_item]() mutable {
        changing_item.manifest.version = "2.0.0";
        assert(changing_catalog.upsert_remote(changing_item, nullptr));
    };
    Storage changing_storage;
    AddonInstaller changing_installer(1, verifier, changing_storage);
    AddonDownloadService changing_service(changing_catalog, changing_source,
                                          changing_installer);
    assert(!changing_service.install(changing_item.manifest.id, &error));
    assert(!changing_storage.began);
    assert(changing_catalog.find(changing_item.manifest.id)->manifest.version == "2.0.0");
    return 0;
}
