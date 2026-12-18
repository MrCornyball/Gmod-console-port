#include "ps4_sandbox_game.hpp"

#include <cstdio>
#include <cstdint>

extern "C" int sceKernelUsleep(unsigned int microseconds);

int main() {
    sandbox::platform::Ps4SandboxGame game("/app0");
    std::string error;

    if (!game.start("maps/gm_construct.bsp",
                    "world_solid/v_1.vert",
                    "world_solid/f_1.frag",
                    1280, 720, &error)) {
        if (!error.empty()) {
            std::fprintf(stderr, "Sandbox startup failed: %s\n", error.c_str());
        } else {
            std::fprintf(stderr, "Sandbox startup failed. Check map and shader assets.\n");
        }
        game.stop();
        return 1;
    }

    // The game owns input polling and gameplay updates. This entry point
    // supplies a bounded frame delta and yields to the PS4 system each frame.
    constexpr float frame_seconds = 1.0f / 60.0f;
    while (game.frame(frame_seconds)) {
        sceKernelUsleep(16667);
    }

    game.stop();
    return 0;
}
