#include "../src/game/addon_registration_api.hpp"

#include <cassert>
#include <string>

using namespace sandbox::game;

int main() {
    SandboxRegistry registry;
    std::string error;
    AddonRegistrationApi api("community.props", registry);

    assert(api.register_prop("crate", "Wooden Crate", "models/crate.mdl",
                             "A simple crate.", &error));
    assert(api.registered_prop_count() == 0);
    assert(api.staged_prop_count() == 1);
    assert(registry.find("community.props.crate") == nullptr);
    assert(!api.register_prop("crate", "Duplicate", "models/crate.mdl", "duplicate", &error));
    assert(!api.register_prop("../escape", "Bad", "models/bad.mdl", "bad", &error));
    assert(!api.register_prop("badpath", "Bad", "../../outside.mdl", "bad", &error));
    assert(!api.register_prop("wrongdir", "Bad", "materials/bad.mdl", "bad", &error));
    assert(!api.register_prop("wrongext", "Bad", "models/bad.vtf", "bad", &error));
    assert(!api.register_prop("nul", std::string("Bad") + static_cast<char>(10) + "Name", "models/a.mdl",
                              "bad text", &error));

    // A second addon transaction may stage the same ID, but its commit must
    // fail cleanly after the first transaction has claimed that ID.
    AddonRegistrationApi collision("community.props", registry);
    assert(collision.register_prop("crate", "Collision", "models/other.mdl", "collision", &error));

    assert(api.commit(&error));
    const SpawnableDefinition* prop = registry.find("community.props.crate");
    assert(prop);
    assert(prop->category == SpawnCategory::Props);
    assert(prop->model_path == "addons/community.props/models/crate.mdl");
    assert(prop->enabled);
    assert(!collision.commit(&error));
    assert(registry.size() == 1);

    AddonRegistrationApi discarded("community.discarded", registry);
    assert(discarded.register_prop("temporary", "Temporary", "models/temp.mdl", "temp", &error));
    discarded.discard();
    assert(discarded.staged_prop_count() == 0);
    assert(!registry.find("community.discarded.temporary"));

    AddonRegistrationApi limited("community.limit", registry);
    for (int i = 0; i < 64; ++i) {
        const std::string id = "prop" + std::to_string(i);
        assert(limited.register_prop(id, "Prop", "models/item.mdl", "desc", &error));
    }
    assert(limited.staged_prop_count() == AddonRegistrationApi::kMaxPropsPerAddon);
    assert(!limited.register_prop("over_limit", "Too many", "models/x.mdl", "limit", &error));
    assert(limited.commit(&error));
    assert(limited.registered_prop_count() == AddonRegistrationApi::kMaxPropsPerAddon);
    return 0;
}
