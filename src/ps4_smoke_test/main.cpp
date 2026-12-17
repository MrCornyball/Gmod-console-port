#include <sstream>
#include <iostream>
#include <cstdint>
#include <cmath>
#include <orbis/libkernel.h>
#include <orbis/_types/pad.h>

#include "../../_common/log.h"
#include "ps4_input.hpp"

std::stringstream debugLogStream;

static void log_button_edges(const Ps4Input &input)
{
    struct ButtonName { uint32_t mask; const char *name; };
    static const ButtonName buttons[] = {
        {ORBIS_PAD_BUTTON_CROSS, "CROSS"},
        {ORBIS_PAD_BUTTON_CIRCLE, "CIRCLE"},
        {ORBIS_PAD_BUTTON_SQUARE, "SQUARE"},
        {ORBIS_PAD_BUTTON_TRIANGLE, "TRIANGLE"},
        {ORBIS_PAD_BUTTON_OPTIONS, "OPTIONS"},
        {ORBIS_PAD_BUTTON_L1, "L1"},
        {ORBIS_PAD_BUTTON_R1, "R1"},
        {ORBIS_PAD_BUTTON_L2, "L2"},
        {ORBIS_PAD_BUTTON_R2, "R2"},
        {ORBIS_PAD_BUTTON_L3, "L3"},
        {ORBIS_PAD_BUTTON_R3, "R3"},
        {ORBIS_PAD_BUTTON_UP, "UP"},
        {ORBIS_PAD_BUTTON_DOWN, "DOWN"},
        {ORBIS_PAD_BUTTON_LEFT, "LEFT"},
        {ORBIS_PAD_BUTTON_RIGHT, "RIGHT"},
        {ORBIS_PAD_BUTTON_TOUCH_PAD, "TOUCHPAD"}
    };

    for (unsigned int i = 0; i < sizeof(buttons) / sizeof(buttons[0]); ++i)
    {
        if (input.pressed(buttons[i].mask))
            DEBUGLOG << "DS4 " << buttons[i].name << " pressed";
        if (input.released(buttons[i].mask))
            DEBUGLOG << "DS4 " << buttons[i].name << " released";
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    DEBUGLOG << "GMod PS4 project: reusable DualShock 4 input layer";
    DEBUGLOG << "This diagnostic is not Garry's Mod gameplay.";

    Ps4Input input;
    if (!input.initialize())
    {
        DEBUGLOG << "PS4 input initialization failed: " << input.lastError();
        for (;;) sceKernelUsleep(1000000);
    }

    DEBUGLOG << "Input ready. Sticks use normalized -1..1 axes; triggers use 0..1.";

    bool wasConnected = false;
    float lastLX = 0.0f, lastLY = 0.0f, lastRX = 0.0f, lastRY = 0.0f;
    float lastL2 = 0.0f, lastR2 = 0.0f;

    for (;;)
    {
        if (input.poll())
        {
            if (!wasConnected)
                DEBUGLOG << "DualShock 4 connected.";
            wasConnected = true;

            log_button_edges(input);

            const float lx = input.leftX(), ly = input.leftY();
            const float rx = input.rightX(), ry = input.rightY();
            const float l2 = input.leftTrigger(), r2 = input.rightTrigger();

            if (std::fabs(lx - lastLX) > 0.10f || std::fabs(ly - lastLY) > 0.10f)
            {
                DEBUGLOG << "Left stick: " << lx << ", " << ly;
                lastLX = lx; lastLY = ly;
            }
            if (std::fabs(rx - lastRX) > 0.10f || std::fabs(ry - lastRY) > 0.10f)
            {
                DEBUGLOG << "Right stick: " << rx << ", " << ry;
                lastRX = rx; lastRY = ry;
            }
            if (std::fabs(l2 - lastL2) > 0.06f || std::fabs(r2 - lastR2) > 0.06f)
            {
                DEBUGLOG << "Triggers: L2=" << l2 << " R2=" << r2;
                lastL2 = l2; lastR2 = r2;
            }
        }
        else if (wasConnected)
        {
            DEBUGLOG << "DualShock 4 disconnected or polling failed: " << input.lastError();
            wasConnected = false;
        }

        sceKernelUsleep(16000);
    }

    return 0;
}
