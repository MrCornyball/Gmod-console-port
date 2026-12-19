#pragma once

#include <string>
#include <vector>

namespace sandbox { namespace game {

struct AddonUserState {
    std::string addon_id;
    bool enabled = false;
    bool favorite = false;
};

class IAddonStateStore {
public:
    virtual ~IAddonStateStore() = default;
    virtual bool load(std::vector<AddonUserState>& states,
                      std::string* error) = 0;
    virtual bool save(const std::vector<AddonUserState>& states,
                      std::string* error) = 0;
};

} } // namespace sandbox::game
