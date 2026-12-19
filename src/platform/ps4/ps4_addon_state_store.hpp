#pragma once

#include "../../game/addon_state_store.hpp"

#include <string>

namespace sandbox { namespace platform {

class Ps4AddonStateStore final : public game::IAddonStateStore {
public:
    explicit Ps4AddonStateStore(std::string file_path);
    bool load(std::vector<game::AddonUserState>& states,
              std::string* error) override;
    bool save(const std::vector<game::AddonUserState>& states,
              std::string* error) override;
private:
    std::string path_;
};

} } // namespace sandbox::platform
