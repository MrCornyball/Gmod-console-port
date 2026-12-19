#pragma once

#include "../../game/addon_script_load_service.hpp"

#include <string>

namespace sandbox { namespace platform {

// Reads only declared Lua source files from the installed addon tree.
// All path traversal is descriptor-relative and rejects symlinks.
class Ps4AddonScriptSource final : public game::IAddonScriptSource {
public:
    explicit Ps4AddonScriptSource(std::string installed_addons_root);
    bool read_script(const std::string& addon_id,
                     const std::string& relative_path,
                     std::string& source,
                     std::string* error) override;
private:
    std::string root_;
};

} } // namespace sandbox::platform
