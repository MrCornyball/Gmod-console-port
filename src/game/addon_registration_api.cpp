#include "addon_registration_api.hpp"

namespace sandbox { namespace game {
namespace {
void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}

bool valid_local_id(const std::string& id) {
    if (id.empty() || id.size() > 64) return false;
    for (unsigned char c : id) {
        const bool valid = (c >= 'a' && c <= 'z') ||
                           (c >= '0' && c <= '9') || c == '_' || c == '-';
        if (!valid) return false;
    }
    return true;
}

bool valid_text(const std::string& value, std::size_t maximum) {
    if (value.empty() || value.size() > maximum) return false;
    for (unsigned char c : value) {
        if (c < 0x20) return false;
        if (c == 0x7f) return false;
    }
    return true;
}
}

AddonRegistrationApi::AddonRegistrationApi(const std::string& addon_id,
                                           SandboxRegistry& registry)
    : addon_id_(addon_id), registry_(registry) {}

bool AddonRegistrationApi::register_prop(const std::string& local_id,
                                         const std::string& display_name,
                                         const std::string& relative_model_path,
                                         const std::string& description,
                                         std::string* error) {
    if (committed_) {
        set_error(error, "addon registration transaction is already committed");
        return false;
    }
    if (!is_valid_spawnable_id(addon_id_)) {
        set_error(error, "addon ID is invalid");
        return false;
    }
    if (!valid_local_id(local_id)) {
        set_error(error, "prop ID must use lowercase letters, digits, dash or underscore");
        return false;
    }
    if (!valid_text(display_name, 128)) {
        set_error(error, "prop name must contain 1 to 128 safe characters");
        return false;
    }
    if (!valid_text(description, 512)) {
        set_error(error, "prop description must contain 1 to 512 safe characters");
        return false;
    }
    if (!is_safe_asset_path(relative_model_path) ||
        relative_model_path.compare(0, 7, "models/") != 0 ||
        relative_model_path.size() < 11 ||
        relative_model_path.compare(relative_model_path.size() - 4, 4, ".mdl") != 0) {
        set_error(error, "prop model path must be a safe models/*.mdl relative path");
        return false;
    }
    if (registered_ids_.size() + staged_.size() >= kMaxPropsPerAddon) {
        set_error(error, "addon prop registration limit reached");
        return false;
    }

    SpawnableDefinition definition;
    definition.id = addon_id_ + "." + local_id;
    definition.name = display_name;
    definition.category = SpawnCategory::Props;
    definition.model_path = "addons/" + addon_id_ + "/" + relative_model_path;
    definition.description = description;
    definition.enabled = true;

    if (!is_safe_asset_path(definition.model_path)) {
        set_error(error, "resolved addon model path is unsafe");
        return false;
    }
    if (registry_.find(definition.id)) {
        set_error(error, "spawnable ID is already registered");
        return false;
    }
    for (const SpawnableDefinition& pending : staged_) {
        if (pending.id == definition.id) {
            set_error(error, "spawnable ID is already staged by this addon");
            return false;
        }
    }
    staged_.push_back(definition);
    if (error) error->clear();
    return true;
}

bool AddonRegistrationApi::commit(std::string* error) {
    if (committed_) {
        set_error(error, "addon registration transaction is already committed");
        return false;
    }
    // Preflight every global ID before changing the shared registry. This makes
    // script load failure and ID collisions leave no partially registered props.
    for (const SpawnableDefinition& definition : staged_) {
        if (registry_.find(definition.id)) {
            set_error(error, "spawnable ID became registered before addon commit");
            return false;
        }
    }
    for (const SpawnableDefinition& definition : staged_) {
        if (!registry_.add(definition, error)) return false;
        registered_ids_.push_back(definition.id);
    }
    staged_.clear();
    committed_ = true;
    if (error) error->clear();
    return true;
}

void AddonRegistrationApi::discard() {
    staged_.clear();
}

} }
