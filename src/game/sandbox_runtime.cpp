#include "sandbox_runtime.hpp"

namespace sandbox { namespace game {

SandboxRuntime::SandboxRuntime(IRawSandboxPad& pad,
                               SandboxInputAdapter& input_adapter,
                               SandboxGameLoop& game_loop)
    : pad_(pad), input_adapter_(input_adapter), game_loop_(game_loop) {}

bool SandboxRuntime::tick(PlayerState& player, float frame_seconds,
                          SandboxFrameResult& result, SandboxCamera& camera) {
    RawSandboxInput raw;
    if (!pad_.poll(raw)) return false;
    SandboxFrameInput input;
    SandboxCamera next_camera;
    if (!input_adapter_.map(player, raw, frame_seconds, input, next_camera))
        return false;
    if (!game_loop_.tick(player, input, next_camera, frame_seconds, result))
        return false;
    camera = next_camera;
    return true;
}

} }
