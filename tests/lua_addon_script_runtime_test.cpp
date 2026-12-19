#include "../src/game/lua_addon_script_runtime.hpp"

#include <cassert>
#include <string>

using namespace sandbox::game;

int main() {
    SandboxRegistry registry;
    LuaAddonScriptRuntime runtime;
    AddonRegistrationApi api("sample.addon", registry);
    std::string error;

    const std::string first =
        "assert(os == nil and io == nil and package == nil and debug == nil)\n"
        "assert(load == nil and dofile == nil and loadfile == nil)\n"\n"
        "assert(pcall == nil and xpcall == nil)\n"
        "saved_register = sandbox.register_prop\n"
        "sandbox.register_prop('crate', 'Wooden Crate', 'models/crate.mdl', 'A test prop')";
    assert(runtime.execute("sample.addon", "lua/autorun/first.lua",
                           first, api, &error));
    assert(registry.find("sample.addon.crate") == nullptr);
    assert(api.staged_prop_count() == 1);

    const std::string second =
        "saved_register('barrel', 'Metal Barrel', 'models/barrel.mdl', 'Second script')";
    assert(runtime.execute("sample.addon", "lua/autorun/second.lua",
                           second, api, &error));
    assert(api.staged_prop_count() == 2);
    assert(api.commit(&error));
    assert(registry.find("sample.addon.crate") != nullptr);
    assert(registry.find("sample.addon.barrel") != nullptr);

    AddonRegistrationApi loop_api("loop.addon", registry);
    assert(!runtime.execute("loop.addon", "lua/autorun/loop.lua",
                            "while true do end", loop_api, &error));
    assert(error.find("instruction") != std::string::npos);

    AddonRegistrationApi memory_api("memory.addon", registry);
    assert(!runtime.execute("memory.addon", "lua/autorun/memory.lua",
                            "local huge = string.rep('x', 12 * 1024 * 1024)",
                            memory_api, &error));
    assert(!error.empty());

    AddonRegistrationApi isolated_api("isolated.addon", registry);
    assert(runtime.execute("isolated.addon", "lua/autorun/isolation.lua",
                            "assert(saved_register == nil); sandbox.register_prop('one', 'One', 'models/one.mdl', 'isolated')",
                            isolated_api, &error));
    assert(isolated_api.staged_prop_count() == 1);
    return 0;
}
