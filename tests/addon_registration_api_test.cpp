#include "../src/game/addon_registration_api.hpp"

#include <cassert>
#include <string>

using namespace sandbox::game;

int main() {
    SandboxRegistry registry;
    AddonRegistrationApi api("community.props", registry);
    std::string error;

    assert(api.register_prop("crate", "Wooden Crate", "models/crate.mdl",
                             "A simple crate.", &error));
    assert(api.registered_prop_count() == 1);
    const SpawnableDefinition* prop = registry.find("community.props.crate");
    assert(prop);
    assert(prop->category == SpawnCategory::Props);
    assert(prop->model_path == "addons/community.props/models/crate.mdl");
    assert(prop->enabled);

    assert(!api.register_prop("../escape", "Bad", "models/bad.mdl", "bad", &error));
    assert(!error.empty());
    assert(!api.register_prop("badpath", "Bad", "../../outside.mdl", "bad", &error));
    assert(!api.register_prop("duplicate", "Duplicate", "models/crate.mdl",
                              "first", &error));
    AddonRegistrationApi second("community.props", registry);
    assert(!second.register_prop("crate", "Collision", "models/other.mdl",
                                 "duplicate global ID", &error));
    assert(!api.register_prop("nul", std::string("Bad\nName"), "models/a.mdl",
                              "bad text", &error));

    for (int i = 0; i < 63; ++i) {
        const std::string id = "prop" + std::to_string(i);
        assert(api.register_prop(id, "Prop", "models/item.mdl", "desc", &error));
    }
    assert(api.registered_prop_count() == AddonRegistrationApi::kMaxPropsPerAddon);
    assert(!api.register_prop("over_limit", "Too many", "models/x.mdl", "limit", &error));
    return 0;
}
