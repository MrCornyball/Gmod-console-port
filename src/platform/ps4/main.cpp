#include "ps4_sandbox_game.hpp"

#include <cstdio>
#include <ctime>
#include <string>

extern "C" int sceKernelUsleep(unsigned int microseconds);

namespace {
double monotonic_seconds() {
    timespec now{};
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) return 0.0;
    return static_cast<double>(now.tv_sec) +
           static_cast<double>(now.tv_nsec) / 1000000000.0;
}
}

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

    double previous = monotonic_seconds();
    while (true) {
        const double current = monotonic_seconds();
        double elapsed = current > previous ? current - previous : (1.0 / 60.0);
        previous = current;
        if (elapsed < 0.001) elapsed = 0.001;
        if (elapsed > 0.1) elapsed = 0.1;

        if (!game.frame(static_cast<float>(elapsed))) break;
        // Yield briefly; frame timing is measured rather than assumed.
        sceKernelUsleep(1000);
    }

    game.stop();
    return 0;
}
