#include "lua_addon_script_runtime.hpp"

extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}

#include <cstdlib>
#include <new>

namespace sandbox { namespace game {
namespace {
struct LuaRuntimeContext {
    AddonRegistrationApi* api = nullptr;
};

struct LuaAllocator {
    std::size_t used = 0;
    std::size_t limit = LuaAddonScriptRuntime::kMemoryLimitBytes;
    std::size_t instructions_left = LuaAddonScriptRuntime::kInstructionLimit;
};

void* bounded_allocator(void* userdata, void* pointer,
                        std::size_t old_size, std::size_t new_size) {
    LuaAllocator* allocator = static_cast<LuaAllocator*>(userdata);
    if (new_size == 0) {
        if (pointer) {
            allocator->used = old_size > allocator->used
                ? 0 : allocator->used - old_size;
            std::free(pointer);
        }
        return nullptr;
    }
    const std::size_t accounted_old = pointer ? old_size : 0;
    if (new_size > accounted_old &&
        new_size - accounted_old > allocator->limit -
            (allocator->used > allocator->limit ? allocator->limit : allocator->used))
        return nullptr;
    void* resized = std::realloc(pointer, new_size);
    if (!resized) return nullptr;
    if (new_size >= accounted_old)
        allocator->used += new_size - accounted_old;
    else
        allocator->used -= accounted_old - new_size;
    return resized;
}

void instruction_hook(lua_State* state, lua_Debug*) {
    void* userdata = nullptr;
    lua_getallocf(state, &userdata);
    LuaAllocator* allocator = static_cast<LuaAllocator*>(userdata);
    constexpr std::size_t kHookInterval = 1000;
    if (!allocator || allocator->instructions_left <= kHookInterval) {
        luaL_error(state, "addon instruction budget exceeded");
        return;
    }
    allocator->instructions_left -= kHookInterval;
}

int register_prop(lua_State* state) {
    LuaRuntimeContext* context = static_cast<LuaRuntimeContext*>(
        lua_touserdata(state, lua_upvalueindex(1)));
    AddonRegistrationApi* api = context ? context->api : nullptr;
    if (!api) return luaL_error(state, "sandbox registration API is outside its script load");
    const char* id = luaL_checkstring(state, 1);
    const char* name = luaL_checkstring(state, 2);
    const char* model = luaL_checkstring(state, 3);
    const char* description = luaL_optstring(state, 4, "Addon prop");
    std::string error;
    if (!api->register_prop(id, name, model, description, &error))
        return luaL_error(state, "%s", error.c_str());
    lua_pushboolean(state, 1);
    return 1;
}

void remove_global(lua_State* state, const char* name) {
    lua_pushnil(state);
    lua_setglobal(state, name);
}

void open_safe_libraries(lua_State* state) {
    luaL_requiref(state, LUA_GNAME, luaopen_base, 1);
    lua_pop(state, 1);
    luaL_requiref(state, LUA_TABLIBNAME, luaopen_table, 1);
    lua_pop(state, 1);
    luaL_requiref(state, LUA_STRLIBNAME, luaopen_string, 1);
    lua_pop(state, 1);
    luaL_requiref(state, LUA_MATHLIBNAME, luaopen_math, 1);
    lua_pop(state, 1);
    luaL_requiref(state, LUA_UTF8LIBNAME, luaopen_utf8, 1);
    lua_pop(state, 1);

    // No filesystem, OS, package loader, bytecode loader, debug API, or
    // unrestricted metatable mutation is exposed to addon code.
    const char* blocked[] = {
        "dofile", "loadfile", "load", "collectgarbage", "rawset",
        "setmetatable", "getmetatable", "print", "warn", nullptr
    };
    for (const char** name = blocked; *name; ++name)
        remove_global(state, *name);

    lua_getglobal(state, "string");
    if (lua_istable(state, -1)) {
        lua_pushnil(state);
        lua_setfield(state, -2, "dump");
    }
    lua_pop(state, 1);
}
} // namespace

struct LuaAddonScriptRuntime::Vm {
    LuaAllocator allocator;
    LuaRuntimeContext context;
    lua_State* state = nullptr;

    Vm() : state(lua_newstate(bounded_allocator, &allocator)) {
        if (!state) return;
        open_safe_libraries(state);
        lua_sethook(state, instruction_hook, LUA_MASKCOUNT, 1000);
    }

    ~Vm() {
        if (state) lua_close(state);
    }
};

LuaAddonScriptRuntime::LuaAddonScriptRuntime() = default;
LuaAddonScriptRuntime::~LuaAddonScriptRuntime() = default;

bool LuaAddonScriptRuntime::execute(const std::string& addon_id,
                                    const std::string& script_path,
                                    const std::string& source,
                                    AddonRegistrationApi& api,
                                    std::string* error) {
    if (error) error->clear();
    if (addon_id.empty() || source.size() > 256u * 1024u) {
        if (error) *error = "invalid addon script identity or source size";
        return false;
    }

    auto found = vms_.find(addon_id);
    if (found == vms_.end()) {
        std::unique_ptr<Vm> created(new (std::nothrow) Vm());
        if (!created || !created->state) {
            if (error) *error = "could not create bounded Lua VM";
            return false;
        }
        if (vms_.size() >= 8) {\n            if (error) *error = "maximum number of active addon Lua VMs reached";\n            return false;\n        }\n        found = vms_.insert(std::make_pair(addon_id, std::move(created))).first;
    }

    Vm& vm = *found->second;
    vm.allocator.instructions_left = kInstructionLimit;\n    vm.context.api = &api;
    lua_State* state = vm.state;
    lua_settop(state, 0);

    lua_newtable(state);
    lua_pushlightuserdata(state, &api);
    lua_pushcclosure(state, register_prop, 1);
    lua_setfield(state, -2, "register_prop");
    lua_setglobal(state, "sandbox");

    const std::string chunk_name = addon_id + ":" + script_path;
    if (luaL_loadbufferx(state, source.data(), source.size(),
                         chunk_name.c_str(), "t") != LUA_OK) {
        if (error) {
            const char* message = lua_tostring(state, -1);
            *error = message ? message : "Lua source compilation failed";
        }
        lua_settop(state, 0);\n        vm.context.api = nullptr;\n        return false;\n    }\n    if (lua_pcall(state, 0, 0, 0) != LUA_OK) {
        if (error) {
            const char* message = lua_tostring(state, -1);
            *error = message ? message : "Lua addon script failed";
        }
        lua_settop(state, 0);\n        vm.context.api = nullptr;\n        return false;\n    }\n    lua_settop(state, 0);\n    vm.context.api = nullptr;\n    return true;
}

} } // namespace sandbox::game
