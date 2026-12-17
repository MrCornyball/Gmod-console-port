#include <sstream>
#include <iostream>
#include <cstdint>
#include <orbis/libkernel.h>
#include <orbis/Pad.h>

#include "../../_common/log.h"

std::stringstream debugLogStream;

static void log_button_changes(uint32_t before, uint32_t after)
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
        const bool wasDown = (before & buttons[i].mask) != 0;
        const bool isDown = (after & buttons[i].mask) != 0;
        if (wasDown != isDown)
            DEBUGLOG << "DS4 " << buttons[i].name << (isDown ? " pressed" : " released");
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);

    DEBUGLOG << "GMod PS4 project: DualShock 4 input milestone";
    DEBUGLOG << "Native PS4 controller polling starting.";
    DEBUGLOG << "This is an input test, not Garry's Mod gameplay.";

    const int initResult = scePadInit();
    if (initResult != 0)
    {
        DEBUGLOG << "scePadInit failed: " << initResult;
        for (;;) sceKernelUsleep(1000000);
    }

    const int padHandle = scePadOpen(1, ORBIS_PAD_PORT_TYPE_STANDARD, 0, nullptr);
    if (padHandle < 0)
    {
        DEBUGLOG << "scePadOpen failed: " << padHandle;
        DEBUGLOG << "Controller handle unavailable; app will remain in diagnostic mode.";
        for (;;) sceKernelUsleep(1000000);
    }

    DEBUGLOG << "DualShock 4 handle opened: " << padHandle;
    DEBUGLOG << "Press buttons or move either stick; changes are written to the debug log.";

    OrbisPadData padData = {};
    uint32_t previousButtons = 0;
    bool hadSuccessfulRead = false;

    for (;;)
    {
        const int readResult = scePadRead(padHandle, &padData, 1);
        if (readResult == 0)
        {
            if (!hadSuccessfulRead)
            {
                DEBUGLOG << "Controller data stream active.";
                hadSuccessfulRead = true;
            }

            log_button_changes(previousButtons, padData.buttons);
            previousButtons = padData.buttons;
        }
        else
        {
            if (hadSuccessfulRead)
                DEBUGLOG << "Controller read interrupted: " << readResult;
            hadSuccessfulRead = false;
            previousButtons = 0;
        }

        sceKernelUsleep(16000);
    }

    scePadClose(padHandle);
    return 0;
}
