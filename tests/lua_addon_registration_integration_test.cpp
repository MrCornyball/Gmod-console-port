#include "../src/game/lua_addon_script_runtime.hpp"
#include "../src/game/spawn_service.hpp"

#include <cassert>
#include <map>
#include <string>

using namespace sandbox::game;

class InstalledScriptSource final : public IAddonScriptSource {
public:
    bool read_script(const std::string&, const std::string& path,
                     std::string& source, std::string* error) override {
        if (path != "lua/autorun/props.lua") {
            if (error) *error = "unexpected script path";
            return false;
        }
        source =
            "assert(os == nil and io == nil and package == nil and debug == nil)\n"
            "sandbox.register_prop('crate', 'Community Crate', "
            "'models/community_crate.mdl', 'Registered by Lua')";
        return true;
    }
};

class MemoryWorld final : public ISpawnWorld {
public:
    bool spawn_model(const std::string& path, const SpawnVector3& position,
                     SpawnedEntityHandle& handle) override {
        model = path;
        spawned_at = position;
        handle = ++next;
        return true;
    }
    bool remove_entity(SpawnedEntityHandle) override { return true; }

    SpawnedEntityHandle next = 0;
    std::string model;
    SpawnVector3 spawned_at;
};

int main() {
    AddonCatalogModel catalog(1);
    AddonCatalogItem addon;
    addon.manifest.id = "community.props";
    addon.manifest.name = "Community Props";
    addon.manifest.author = "integration test";
    addon.manifest.version = "1.0.0";
    addon.manifest.game_api_version = 1;
    const std::string script_path = "lua/autorun/props.lua";
    const std::string script_source =
        "assert(os == nil and io == nil and package == nil and debug == nil)\n"
        "sandbox.register_prop('crate', 'Community Crate', "
        "'models/community_crate.mdl', 'Registered by Lua')";
    addon.manifest.files.push_back(
        {script_path, std::string(64, 'a'), script_source.size()});
    addon.installed = true;
    addon.enabled = true;
    addon.compatible = true;
    std::string error;
    assert(catalog.add(addon, &error));

    SandboxRegistry registry;
    InstalledScriptSource source;
    LuaAddonScriptRuntime runtime;
    AddonScriptLoadService loader(catalog, registry, source, runtime);
    AddonScriptLoadResult loaded;
    assert(loader.load_enabled(loaded, &error));
    assert(loaded.addons_loaded == 1);
    assert(loaded.scripts_executed == 1);
    assert(loaded.props_registered == 1);

    const SpawnableDefinition* definition =
        registry.find("community.props.crate");
    assert(definition);
    assert(definition->category == SpawnCategory::Props);
    assert(definition->model_path ==
           "addons/community.props/models/community_crate.mdl");

    MemoryWorld world;
    SpawnService spawner(registry, world);
    SpawnResult spawned;
    assert(spawner.spawn("community.props.crate", {0.0f, 0.0f, 64.0f},
                         {1.0f, 0.0f, 0.0f}, 96.0f, spawned, &error));
    assert(spawned.handle != 0);
    assert(world.model == definition->model_path);
    assert(world.spawned_at.x == 96.0f);
    assert(world.spawned_at.z == 64.0f);
    return 0;
}
