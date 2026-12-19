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
        item.manifest.version = "2.0";
        out.push_back(item);
        return true;
    }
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
    SandboxSession session(empty_map, pad, nullptr, &installed, &state_store,
                           &catalog_source);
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
