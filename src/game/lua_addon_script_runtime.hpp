#pragma once

#include "addon_script_load_service.hpp"

#include <map>
#include <memory>
#include <string>

struct lua_State;

namespace sandbox { namespace game {

// Restricted Lua 5.4 runtime. Each addon receives its own persistent VM;
// scripts within that addon share globals, but different addons cannot.
class LuaAddonScriptRuntime final : public IAddonScriptRuntime {
public:
    static constexpr std::size_t kMemoryLimitBytes = 8u * 1024u * 1024u;
    static constexpr std::size_t kInstructionLimit = 2u * 1024u * 1024u;\n    static constexpr std::size_t kMaxAddonVms = 8;

    LuaAddonScriptRuntime();
    ~LuaAddonScriptRuntime() override;
    LuaAddonScriptRuntime(const LuaAddonScriptRuntime&) = delete;
    LuaAddonScriptRuntime& operator=(const LuaAddonScriptRuntime&) = delete;

    bool execute(const std::string& addon_id,
                 const std::string& script_path,
                 const std::string& source,
                 AddonRegistrationApi& api,
                 std::string* error) override;

private:
    struct Vm;
    std::map<std::string, std::unique_ptr<Vm>> vms_;
};

} } // namespace sandbox::game
