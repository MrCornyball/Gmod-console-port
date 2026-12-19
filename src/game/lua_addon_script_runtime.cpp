#include "lua_addon_script_runtime.hpp"

extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}

#include <cstdlib>
#include <cstring>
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
    const std::size_t accounted_used =
        allocator->used > allocator->limit ? allocator->limit : allocator->used;
    if (new_size > accounted_old &&
        new_size - accounted_old > allocator->limit - accounted_used)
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
    if (!api)
        return luaL_error(state, "sandbox registration API is outside its script load");

    const char* id = luaL_checkstring(state, 1);
    const char* name = luaL_checkstring(state, 2);
    const char* model = luaL_checkstring(state, 3);
    const char* description = luaL_optstring(state, 4, "Addon prop");

    bool registered = false;
    char error_message[512] = {};
    {
        std::string error;
        registered = api->register_prop(id, name, model, description, &error);
        if (!registered) {
            const std::size_t count = error.size() < sizeof(error_message) - 1
                ? error.size() : sizeof(error_message) - 1;
            if (count) std::memcpy(error_message, error.data(), count);
        }
    }
    if (!registered)
        return luaL_error(state, "%s", error_message[0]
            ? error_message : "prop registration failed");

    lua_pushboolean(state, 1);
    return 1;
}

void remove_global(lua_State* state, const char* name) {
    lua_pushnil(state);
    lua_setglobal(state, name);
}

struct LuaScriptRequest {
    const char* source = nullptr;
    std::size_t source_size = 0;
    const char* chunk_name = nullptr;
};

int protected_execute(lua_State* state) {
    LuaRuntimeContext* context = static_cast<LuaRuntimeContext*>(
        lua_touserdata(state, lua_upvalueindex(1)));
    const LuaScriptRequest* request = static_cast<const LuaScriptRequest*>(
        lua_touserdata(state, 1));
    if (!context || !context->api || !request || !request->source ||
        !request->chunk_name)
        return luaL_error(state, "invalid addon script execution context");

    lua_newtable(state);
    lua_pushlightuserdata(state, context);
    lua_pushcclosure(state, register_prop, 1);
    lua_setfield(state, -2, "register_prop");
    lua_setglobal(state, "sandbox");

    if (luaL_loadbufferx(state, request->source, request->source_size,
                         request->chunk_name, "t") != LUA_OK)
        return lua_error(state);
    if (lua_pcall(state, 0, 0, 0) != LUA_OK)
        return lua_error(state);
    return 0;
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

    const char* blocked[] = {
        "dofile", "loadfile", "load", "collectgarbage", "rawset",
        "setmetatable", "getmetatable", "pcall", "xpcall", "print", "warn", nullptr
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
    int execute_reference = LUA_NOREF;

    Vm() : state(lua_newstate(bounded_allocator, &allocator)) {
        if (!state) return;
        open_safe_libraries(state);
        lua_pushlightuserdata(state, &context);
        lua_pushcclosure(state, protected_execute, 1);
        execute_reference = luaL_ref(state, LUA_REGISTRYINDEX);
        lua_sethook(state, instruction_hook, LUA_MASKCOUNT, 1000);
    }

    ~Vm() {
        if (state) lua_close(state);
    }
};

LuaAddonScriptRuntime::LuaAddonScriptRuntime() = default;
LuaAddonScriptRuntime::~LuaAddonScriptRuntime() = default;

void LuaAddonScriptRuntime::finish_addon(const std::string& addon_id) {
    if (active_addon_id_ == addon_id) {
        vm_.reset();
        active_addon_id_.clear();
    }
}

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

    if (vm_ && active_addon_id_ != addon_id) {
        if (error) *error = "finish the previous addon VM before starting another addon";
        return false;
    }
    if (!vm_) {
        vm_.reset(new (std::nothrow) Vm());
        if (!vm_ || !vm_->state) {
            vm_.reset();
            if (error) *error = "could not create bounded Lua VM";
            return false;
        }
        active_addon_id_ = addon_id;
    }

    Vm& vm = *vm_;
    vm.allocator.instructions_left = kInstructionLimit;
    vm.context.api = &api;
    lua_State* state = vm.state;
    lua_settop(state, 0);

    const std::string chunk_name = addon_id + ":" + script_path;
    const LuaScriptRequest request = {
        source.data(), source.size(), chunk_name.c_str()
    };
    lua_rawgeti(state, LUA_REGISTRYINDEX, vm.execute_reference);
    lua_pushlightuserdata(state, const_cast<LuaScriptRequest*>(&request));
    if (lua_pcall(state, 1, 0, 0) != LUA_OK) {
        if (error) {
            const char* message = lua_tostring(state, -1);
            *error = message ? message : "Lua addon script failed";
        }
        lua_settop(state, 0);
        vm.context.api = nullptr;
        return false;
    }

    lua_settop(state, 0);
    vm.context.api = nullptr;
    return true;
}

} } // namespace sandbox::game
