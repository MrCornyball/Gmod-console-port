#pragma once

#include "sandbox_registry.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace sandbox { namespace game {

// Narrow registration boundary intended for a future embedded Lua runtime.
// It deliberately exposes data registration only: addon scripts cannot call
// filesystem, process, network, native-code, or engine internals through it.
class AddonRegistrationApi {
public:
    static constexpr std::size_t kMaxPropsPerAddon = 64;

    AddonRegistrationApi(const std::string& addon_id, SandboxRegistry& registry);

    bool register_prop(const std::string& local_id,
                       const std::string& display_name,
                       const std::string& relative_model_path,
                       const std::string& description,
                       std::string* error = nullptr);

    // Registrations remain staged until commit succeeds. A failed script can discard them.
    bool commit(std::string* error = nullptr);
    void discard();
    std::size_t registered_prop_count() const { return registered_ids_.size(); }
    std::size_t staged_prop_count() const { return staged_.size(); }
    const std::string& addon_id() const { return addon_id_; }

private:
    std::string addon_id_;
    SandboxRegistry& registry_;
    std::vector<std::string> registered_ids_;
    std::vector<SpawnableDefinition> staged_;
    bool committed_ = false;
};

} }
