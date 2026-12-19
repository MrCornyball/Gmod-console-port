#pragma once

#include "addon_catalog_model.hpp"
#include "addon_registration_api.hpp"

#include <cstddef>
#include <string>

namespace sandbox { namespace game {

class IAddonScriptSource {
public:
    virtual ~IAddonScriptSource() = default;
    virtual bool read_script(const std::string& addon_id,
                             const std::string& relative_path,
                             std::string& source,
                             std::string* error) = 0;
};

// Implementations must execute Lua in a restricted state, expose only the
// supplied registration API, and enforce instruction/time and memory budgets.
class IAddonScriptRuntime {
public:
    virtual ~IAddonScriptRuntime() = default;
    virtual void finish_addon(const std::string&) {}\n    virtual bool execute(const std::string& addon_id,
                         const std::string& script_path,
                         const std::string& source,
                         AddonRegistrationApi& api,
                         std::string* error) = 0;
};

struct AddonScriptLoadResult {
    std::size_t addons_loaded = 0;
    std::size_t scripts_executed = 0;
    std::size_t props_registered = 0;
};

class AddonScriptLoadService {
public:
    static constexpr std::size_t kMaxScriptsPerAddon = 64;
    static constexpr std::size_t kMaxScriptBytes = 256u * 1024u;
    static constexpr std::size_t kMaxAddonScriptBytes = 2u * 1024u * 1024u;

    AddonScriptLoadService(AddonCatalogModel& catalog,
                           SandboxRegistry& registry,
                           IAddonScriptSource& source,
                           IAddonScriptRuntime& runtime);

    bool load_enabled(AddonScriptLoadResult& result,
                      std::string* error = nullptr);

private:
    AddonCatalogModel& catalog_;
    SandboxRegistry& registry_;
    IAddonScriptSource& source_;
    IAddonScriptRuntime& runtime_;
};

} }
