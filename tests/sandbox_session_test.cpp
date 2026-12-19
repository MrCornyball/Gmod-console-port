#include "../src/game/sandbox_session.hpp"

#include <cassert>

using namespace sandbox::game;

class FakeInstalledAddons final : public IInstalledAddonSource {
public:
    bool list_installed(std::vector<AddonManifest>& out, std::string*) override {
        AddonManifest manifest;
        manifest.id = "local.session_test";
        manifest.name = "Session Test";
        manifest.author = "Test";
        manifest.version = "1.0.0";
        AddonFileEntry file;
        file.path = "lua/autorun/test.lua";
        file.sha256 = std::string(64, 'a');
        file.size_bytes = 4;
        manifest.files.push_back(file);
        out.push_back(manifest);
        return true;
    }
};

class FakeCatalogSource final : public IAddonCatalogSource {
public:
    bool fetch_catalog(std::vector<AddonCatalogItem>& out, std::string*) override {
        AddonCatalogItem item;
        item.manifest.id = "remote.session_test";
        item.manifest.name = "Remote Test";
        item.manifest.author = "Community";
        item.manifest.version = "2.0.0";
        AddonFileEntry file;
        file.path = "lua/autorun/init.lua";
        file.sha256 = std::string(64, 'a');
        file.size_bytes = 4;
        item.manifest.files.push_back(file);
        out.push_back(item);
        return true;
    }
};

class FakePackageSource final : public IAddonPackageSource {
public:
    AddonManifest manifest;
    bool fetch(const std::string&, const std::string&, AddonManifest& out,
               std::vector<AddonPayload>& payloads, std::string*) override {
        out = manifest;
        AddonPayload payload;
        payload.path = manifest.files[0].path;
        payload.bytes = "data";
        payloads.push_back(payload);
        return true;
    }
};
class FakeHashVerifier final : public IAddonHashVerifier {
public:
    bool matches_sha256(const std::string& bytes, const std::string& hash) override {
        return bytes == "data" && hash == std::string(64, 'a');
    }
};
class FakeAddonStorage final : public IAddonStorageTransaction {
public:
    bool begin(const std::string&, const std::string&) override { began = true; return true; }
    bool write_file(const std::string&, const std::string&) override { return true; }
    bool commit() override { return true; }
    void rollback() override {}
    bool began = false;
};

class FakeAddonStateStore final : public IAddonStateStore {
public:
    bool load(std::vector<AddonUserState>& out, std::string*) override {
        AddonUserState state;
        state.addon_id = "local.session_test";
        state.enabled = true;
        state.favorite = true;
        out.push_back(state);
        return true;
    }
    bool save(const std::vector<AddonUserState>& states, std::string*) override {
        saved = states;
        return true;
    }
    std::vector<AddonUserState> saved;
};

class FakeSessionPad final : public IRawSandboxPad {
public:
    RawSandboxInput state;
    bool poll(RawSandboxInput& out) override { out = state; return true; }
};

int main() {
    sandbox::bsp::Document empty_map;
    FakeSessionPad pad;
    FakeInstalledAddons installed;
    FakeAddonStateStore state_store;
    FakeCatalogSource catalog_source;
    FakePackageSource package_source;
    package_source.manifest.id = "remote.session_test";
    package_source.manifest.name = "Remote Test";
    package_source.manifest.author = "Community";
    package_source.manifest.version = "2.0.0";
    AddonFileEntry package_file;
    package_file.path = "lua/autorun/init.lua";
    package_file.sha256 = std::string(64, 'a');
    package_file.size_bytes = 4;
    package_source.manifest.files.push_back(package_file);
    FakeHashVerifier hash_verifier;
    FakeAddonStorage addon_storage;
    SandboxSession session(empty_map, pad, nullptr, &installed, &state_store,
                           &catalog_source, &package_source, &hash_verifier,
                           &addon_storage);
    assert(session.ready());
    assert(session.registry().size() == 3);
    assert(session.addon_catalog().find("local.session_test") != nullptr);
    assert(session.addon_catalog().find("local.session_test")->installed);
    assert(session.addon_catalog().find("local.session_test")->enabled);
    assert(session.addon_catalog().find("local.session_test")->favorite);
    std::string catalog_error;
    assert(session.refresh_addon_catalog(&catalog_error));
    assert(catalog_error.empty());
    assert(session.addon_catalog().find("remote.session_test") != nullptr);
    assert(session.install_addon("remote.session_test", &catalog_error));
    assert(addon_storage.began);
    assert(session.addon_catalog().find("remote.session_test")->installed);
    assert(session.registry().find("props.wood_crate") != nullptr);
    assert(session.registry().find("props.oil_drum") != nullptr);
    assert(session.registry().find("props.chair") != nullptr);

    SandboxFrameResult result;
    SandboxCamera camera;
    pad.state.buttons.menu_toggle = true;
    assert(session.tick(1.0f/60.0f, result, camera));
    assert(session.spawn_menu_open() && result.menu.opened);

    pad.state.buttons.menu_toggle = false;
    assert(session.tick(1.0f/60.0f, result, camera));
    pad.state.buttons.menu_confirm = true;
    assert(session.tick(1.0f/60.0f, result, camera));
    assert(result.menu.spawn_succeeded);
    assert(session.world().entity_count() == 1);
    assert(session.world().entity_at(0)->model_path ==
           "models/props_junk/wood_crate001a.mdl");
    return 0;
}
