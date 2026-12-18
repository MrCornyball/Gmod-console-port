#include "../src/game/sandbox_session.hpp"

#include <cassert>

using namespace sandbox::game;

class FakeSessionPad final : public IRawSandboxPad {
public:
    RawSandboxInput state;
    bool poll(RawSandboxInput& out) override { out = state; return true; }
};

int main() {
    sandbox::bsp::Document empty_map;
    FakeSessionPad pad;
    SandboxSession session(empty_map, pad);
    assert(session.ready());
    assert(session.registry().size() == 3);
    assert(session.registry().find("props.wood_crate") != nullptr);
    assert(session.registry().find("props.oil_drum") != nullptr);
    assert(session.registry().find("props.chair") != nullptr);

    SandboxFrameResult result;
    SandboxCamera camera;
    pad.state.buttons.menu_toggle = true;
    assert(session.tick(1.0f/60.0f, result, camera));
    assert(session.spawn_menu_open() && result.menu.opened);

    pad.state.buttons.menu_toggle = false;
    assert(session.tick(1.0f/60.0f, result, camera));
    pad.state.buttons.menu_confirm = true;
    assert(session.tick(1.0f/60.0f, result, camera));
    assert(result.menu.spawn_succeeded);
    assert(session.world().entity_count() == 1);
    assert(session.world().entity_at(0)->model_path ==
           "models/props_junk/wood_crate001a.mdl");
    return 0;
}
