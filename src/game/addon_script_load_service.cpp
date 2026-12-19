#include "addon_script_load_service.hpp"

#include <algorithm>
#include <cctype>
#include <limits>
#include <vector>

namespace sandbox { namespace game {
namespace {
void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}

bool is_lua_script(const std::string& path) {
    return path.size() >= 5 && path.compare(0, 4, "lua/") == 0 &&
           path.compare(path.size() - 4, 4, ".lua") == 0 &&
           is_safe_asset_path(path);
}
}

AddonScriptLoadService::AddonScriptLoadService(AddonCatalogModel& catalog,
                                               SandboxRegistry& registry,
                                               IAddonScriptSource& source,
                                               IAddonScriptRuntime& runtime)
    : catalog_(catalog), registry_(registry), source_(source), runtime_(runtime) {}

bool AddonScriptLoadService::load_enabled(AddonScriptLoadResult& result,
                                          std::string* error) {
    result = AddonScriptLoadResult{};
    if (error) error->clear();

    for (std::size_t i = 0; i < catalog_.size(); ++i) {
        const AddonCatalogItem* item = catalog_.at(i);
        if (!item || !item->installed || !item->enabled || !item->compatible)
            continue;

        std::vector<std::string> scripts;
        for (const AddonFileEntry& file : item->manifest.files) {
            if (file.path.compare(0, 4, "lua/") != 0) continue;
            if (!is_lua_script(file.path)) {
                set_error(error, "addon contains an unsafe Lua script path");
                return false;
            }
            if (scripts.size() >= kMaxScriptsPerAddon) {
                set_error(error, "addon exceeds the Lua script count limit");
                return false;
            }
            scripts.push_back(file.path);
        }
        if (scripts.empty()) continue;
        std::sort(scripts.begin(), scripts.end());

        AddonRegistrationApi api(item->manifest.id, registry_);
        std::size_t addon_bytes = 0;
        for (const std::string& path : scripts) {
            std::string source;
            std::string source_error;
            if (!source_.read_script(item->manifest.id, path, source, &source_error)) {
                api.discard();
                runtime_.finish_addon(item->manifest.id);
                if (error) *error = source_error.empty()
                    ? "could not read addon Lua script" : source_error;
                return false;
            }
            if (source.size() > kMaxScriptBytes ||
                addon_bytes > kMaxAddonScriptBytes - source.size()) {
                api.discard();
                runtime_.finish_addon(item->manifest.id);
                set_error(error, "addon Lua source exceeds its size limit");
                return false;
            }
            addon_bytes += source.size();

            std::string runtime_error;
            if (!runtime_.execute(item->manifest.id, path, source, api, &runtime_error)) {
                api.discard();
                runtime_.finish_addon(item->manifest.id);
                if (error) *error = runtime_error.empty()
                    ? "addon Lua script execution failed" : runtime_error;
                return false;
            }
            ++result.scripts_executed;
        }

        const std::size_t pending = api.staged_prop_count();
        if (!api.commit(error)) {
            api.discard();
            runtime_.finish_addon(item->manifest.id);
            return false;
        }
        runtime_.finish_addon(item->manifest.id);
        ++result.addons_loaded;
        result.props_registered += pending;
    }
    return true;
}

} }
