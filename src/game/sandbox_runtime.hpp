#pragma once

#include "raw_pad_input.hpp"
#include "sandbox_game_loop.hpp"
#include "sandbox_input_adapter.hpp"

namespace sandbox { namespace game {

class SandboxRuntime {
public:
    SandboxRuntime(IRawSandboxPad& pad, SandboxInputAdapter& input_adapter,
                   SandboxGameLoop& game_loop);

    bool tick(PlayerState& player, float frame_seconds,
              SandboxFrameResult& result, SandboxCamera& camera);

private:
    IRawSandboxPad& pad_;
    SandboxInputAdapter& input_adapter_;
    SandboxGameLoop& game_loop_;
};

} }
