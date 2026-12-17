#include "ps4_input.hpp"

#include <orbis/UserService.h>

Ps4Input::Ps4Input()
    : userId(ORBIS_USER_SERVICE_USER_ID_INVALID),
      padHandle(-1),
      previousButtons(0),
      currentButtons(0),
      data{},
      userServiceInitialized(false),
      padInitialized(false),
      isConnected(false),
      errorCode(0)
{
    data.leftStick.x = 128;
    data.leftStick.y = 128;
    data.rightStick.x = 128;
    data.rightStick.y = 128;
}

Ps4Input::~Ps4Input()
{
    if (padHandle >= 0)
        scePadClose(padHandle);
    if (userServiceInitialized)
        sceUserServiceTerminate();
}

bool Ps4Input::initialize()
{
    errorCode = scePadInit();
    if (errorCode != 0)
        return false;
    padInitialized = true;

    OrbisUserServiceInitializeParams params{};
    params.priority = ORBIS_KERNEL_PRIO_FIFO_LOWEST;
    errorCode = sceUserServiceInitialize(&params);
    if (errorCode != 0)
        return false;
    userServiceInitialized = true;

    errorCode = sceUserServiceGetInitialUser(&userId);
    if (errorCode != 0 || userId == ORBIS_USER_SERVICE_USER_ID_INVALID)
        return false;

    padHandle = scePadOpen(userId, ORBIS_PAD_PORT_TYPE_STANDARD, 0, nullptr);
    if (padHandle < 0)
    {
        errorCode = padHandle;
        return false;
    }

    errorCode = 0;
    return true;
}

bool Ps4Input::poll()
{
    if (padHandle < 0)
    {
        errorCode = -1;
        return false;
    }

    const int readCount = scePadRead(padHandle, &data, 1);
    if (readCount <= 0 || !data.connected)
    {
        errorCode = readCount < 0 ? readCount : 0;
        previousButtons = currentButtons;
        currentButtons = 0;
        data.leftStick.x = 128;
        data.leftStick.y = 128;
        data.rightStick.x = 128;
        data.rightStick.y = 128;
        data.analogButtons.l2 = 0;
        data.analogButtons.r2 = 0;
        isConnected = false;
        return false;
    }

    errorCode = 0;
    previousButtons = currentButtons;
    currentButtons = data.buttons;
    isConnected = true;
    return true;
}

bool Ps4Input::down(uint32_t button) const
{
    return (currentButtons & button) != 0;
}

bool Ps4Input::pressed(uint32_t button) const
{
    return (currentButtons & button) != 0 && (previousButtons & button) == 0;
}

bool Ps4Input::released(uint32_t button) const
{
    return (currentButtons & button) == 0 && (previousButtons & button) != 0;
}

float Ps4Input::normalizeStick(uint8_t value)
{
    return (static_cast<float>(value) - 128.0f) / 127.0f;
}

float Ps4Input::leftX() const { return normalizeStick(data.leftStick.x); }
float Ps4Input::leftY() const { return -normalizeStick(data.leftStick.y); }
float Ps4Input::rightX() const { return normalizeStick(data.rightStick.x); }
float Ps4Input::rightY() const { return -normalizeStick(data.rightStick.y); }
float Ps4Input::leftTrigger() const { return static_cast<float>(data.analogButtons.l2) / 255.0f; }
float Ps4Input::rightTrigger() const { return static_cast<float>(data.analogButtons.r2) / 255.0f; }
