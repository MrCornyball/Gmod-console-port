#pragma once

#include "addon_script_load_service.hpp"

#include <memory>
#include <string>

struct lua_State;

namespace sandbox { namespace game {

// Restricted Lua 5.4 runtime. Each addon receives its own persistent VM;
// scripts within that addon share globals, but different addons cannot.
class LuaAddonScriptRuntime final : public IAddonScriptRuntime {
public:
    static constexpr std::size_t kMemoryLimitBytes = 8u * 1024u * 1024u;
    static constexpr std::size_t kInstructionLimit = 2u * 1024u * 1024u;
    static constexpr std::size_t kMaxAddonVms = 8;

    LuaAddonScriptRuntime();
    ~LuaAddonScriptRuntime() override;
    LuaAddonScriptRuntime(const LuaAddonScriptRuntime&) = delete;
    LuaAddonScriptRuntime& operator=(const LuaAddonScriptRuntime&) = delete;

    void finish_addon(const std::string& addon_id) override;\n\n    bool execute(const std::string& addon_id,
                 const std::string& script_path,
                 const std::string& source,
                 AddonRegistrationApi& api,
                 std::string* error) override;

private:
    struct Vm;
    std::unique_ptr<Vm> vm_;\n    std::string active_addon_id_;
};

} } // namespace sandbox::game
