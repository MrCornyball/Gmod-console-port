#pragma once

#include <cstdint>
#include <orbis/Pad.h>

class Ps4Input
{
public:
    Ps4Input();
    ~Ps4Input();

    Ps4Input(const Ps4Input &) = delete;
    Ps4Input &operator=(const Ps4Input &) = delete;

    bool initialize();
    bool poll();

    bool down(uint32_t button) const;
    bool pressed(uint32_t button) const;
    bool released(uint32_t button) const;

    // Stick axes are normalized to [-1.0, 1.0], with 0.0 at rest.
    float leftX() const;
    float leftY() const;
    float rightX() const;
    float rightY() const;

    // Analog trigger values are normalized to [0.0, 1.0].
    float leftTrigger() const;
    float rightTrigger() const;

    bool connected() const { return isConnected; }
    int lastError() const { return errorCode; }

private:
    int userId;
    int padHandle;
    uint32_t previousButtons;
    uint32_t currentButtons;
    OrbisPadData data;
    bool userServiceInitialized;
    bool padInitialized;
    bool isConnected;
    int errorCode;

    static float normalizeStick(uint8_t value);
};
