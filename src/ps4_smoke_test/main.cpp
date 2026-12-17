#include <sstream>
#include <iostream>
#include <cstdint>
#include <cstdlib>
#include <orbis/libkernel.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>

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

static int get_initial_user_id()
{
    OrbisUserServiceInitializeParams params = {};
    params.priority = ORBIS_KERNEL_PRIO_FIFO_LOWEST;

    int result = sceUserServiceInitialize(&params);
    if (result != 0)
    {
        DEBUGLOG << "sceUserServiceInitialize failed: " << result;
        return ORBIS_USER_SERVICE_USER_ID_INVALID;
    }

    int userId = ORBIS_USER_SERVICE_USER_ID_INVALID;
    result = sceUserServiceGetInitialUser(&userId);
    if (result != 0 || userId == ORBIS_USER_SERVICE_USER_ID_INVALID)
    {
        DEBUGLOG << "Could not get the active PS4 user: " << result;
        return ORBIS_USER_SERVICE_USER_ID_INVALID;
    }

    DEBUGLOG << "Using active PS4 user ID: " << userId;
    return userId;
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

    const int userId = get_initial_user_id();
    if (userId == ORBIS_USER_SERVICE_USER_ID_INVALID)
    {
        DEBUGLOG << "No active PS4 user; cannot open the controller.";
        for (;;) sceKernelUsleep(1000000);
    }

    const int padHandle = scePadOpen(userId, ORBIS_PAD_PORT_TYPE_STANDARD, 0, nullptr);
    if (padHandle < 0)
    {
        DEBUGLOG << "scePadOpen failed: " << padHandle;
        for (;;) sceKernelUsleep(1000000);
    }

    DEBUGLOG << "DualShock 4 handle opened: " << padHandle;
    DEBUGLOG << "Press buttons or move either stick; changes are written to the debug log.";

    OrbisPadData padData = {};
    uint32_t previousButtons = 0;
    bool hadSuccessfulRead = false;
    uint8_t previousLeftX = 128, previousLeftY = 128;
    uint8_t previousRightX = 128, previousRightY = 128;
    uint8_t previousL2 = 0, previousR2 = 0;

    for (;;)
    {
        const int readResult = scePadRead(padHandle, &padData, 1);
        if (readResult == 0 && padData.connected)
        {
            if (!hadSuccessfulRead)
            {
                DEBUGLOG << "Controller data stream active.";
                hadSuccessfulRead = true;
            }

            log_button_changes(previousButtons, padData.buttons);
            previousButtons = padData.buttons;

            if (std::abs(static_cast<int>(padData.leftStick.x) - previousLeftX) >= 12 ||
                std::abs(static_cast<int>(padData.leftStick.y) - previousLeftY) >= 12)
            {
                DEBUGLOG << "Left stick: x=" << static_cast<int>(padData.leftStick.x)
                         << " y=" << static_cast<int>(padData.leftStick.y);
                previousLeftX = padData.leftStick.x;
                previousLeftY = padData.leftStick.y;
            }

            if (std::abs(static_cast<int>(padData.rightStick.x) - previousRightX) >= 12 ||
                std::abs(static_cast<int>(padData.rightStick.y) - previousRightY) >= 12)
            {
                DEBUGLOG << "Right stick: x=" << static_cast<int>(padData.rightStick.x)
                         << " y=" << static_cast<int>(padData.rightStick.y);
                previousRightX = padData.rightStick.x;
                previousRightY = padData.rightStick.y;
            }

            if (std::abs(static_cast<int>(padData.analogButtons.l2) - previousL2) >= 16 ||
                std::abs(static_cast<int>(padData.analogButtons.r2) - previousR2) >= 16)
            {
                DEBUGLOG << "Triggers: L2=" << static_cast<int>(padData.analogButtons.l2)
                         << " R2=" << static_cast<int>(padData.analogButtons.r2);
                previousL2 = padData.analogButtons.l2;
                previousR2 = padData.analogButtons.r2;
            }
        }
        else
        {
            if (hadSuccessfulRead)
                DEBUGLOG << "Controller disconnected or read interrupted: " << readResult;
            hadSuccessfulRead = false;
            previousButtons = 0;
        }

        sceKernelUsleep(16000);
    }

    scePadClose(padHandle);
    sceUserServiceTerminate();
    return 0;
}
