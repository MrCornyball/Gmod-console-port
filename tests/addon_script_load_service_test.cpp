#include "../src/game/addon_script_load_service.hpp"

#include <cassert>
#include <map>
#include <string>
#include <vector>

using namespace sandbox::game;

class FakeSource : public IAddonScriptSource {
public:
    std::map<std::string, std::string> scripts;
    bool fail_read = false;
    bool read_script(const std::string&, const std::string& path,
                     std::string& source, std::string* error) override {
        if (fail_read || scripts.find(path) == scripts.end()) {
            if (error) *error = "fake read failure";
            return false;
        }
        source = scripts[path];
        return true;
    }
};

class FakeRuntime : public IAddonScriptRuntime {
public:
    bool fail = false;
    std::size_t calls = 0;
    std::size_t finishes = 0;
    void finish_addon(const std::string&) override { ++finishes; }
    bool execute(const std::string&, const std::string&,
                 const std::string& source, AddonRegistrationApi& api,
                 std::string* error) override {
        ++calls;
        if (fail) {
            api.register_prop("partial", "Partial", "models/partial.mdl", "staged", error);
            if (error) *error = "script rejected";
            return false;
        }
        if (source == "register") {
            return api.register_prop("crate", "Addon Crate", "models/crate.mdl",
                                     "from script", error);
        }
        return true;
    }
};

static AddonCatalogItem make_addon(const std::string& id, bool enabled,
                                   const std::string& path) {
    AddonCatalogItem item;
    item.manifest.id = id;
    item.manifest.name = id;
    item.manifest.author = "test";
    item.manifest.version = "1.0.0";
    item.manifest.game_api_version = 1;
    item.manifest.files.push_back({path, std::string(64, 'a'), 8});
    item.installed = true;
    item.enabled = enabled;
    item.compatible = true;
    return item;
}

int main() {
    std::string error;
    AddonCatalogModel catalog(1);
    assert(catalog.add(make_addon("community.props", true, "lua/autorun/main.lua"), &error));
    assert(catalog.add(make_addon("community.disabled", false, "lua/autorun/off.lua"), &error));
    SandboxRegistry registry;
    FakeSource source;
    source.scripts["lua/autorun/main.lua"] = "register";
    source.scripts["lua/autorun/off.lua"] = "register";
    FakeRuntime runtime;
    AddonScriptLoadService service(catalog, registry, source, runtime);
    AddonScriptLoadResult result;
    assert(service.load_enabled(result, &error));
    assert(result.addons_loaded == 1 && result.scripts_executed == 1);
    assert(result.props_registered == 1);
    assert(registry.find("community.props.crate"));
    assert(!registry.find("community.disabled.crate"));
    assert(runtime.finishes == 1);

    AddonCatalogModel failing_catalog(1);
    assert(failing_catalog.add(make_addon("community.fail", true, "lua/autorun/fail.lua"), &error));
    FakeSource failing_source;
    failing_source.scripts["lua/autorun/fail.lua"] = "register";
    FakeRuntime failing_runtime;
    failing_runtime.fail = true;
    SandboxRegistry failing_registry;
    AddonScriptLoadService failing_service(failing_catalog, failing_registry,
                                           failing_source, failing_runtime);
    assert(!failing_service.load_enabled(result, &error));
    assert(!failing_registry.find("community.fail.partial"));
    assert(failing_registry.size() == 0);
    assert(failing_runtime.finishes == 1);

    return 0;
}
