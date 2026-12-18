#pragma once

#include "raw_pad_input.hpp"

#include <cstdint>
#include <orbis/Pad.h>

namespace sandbox { namespace game {

class Ps4PadInput final : public IRawSandboxPad {
public:
    Ps4PadInput() = default;
    ~Ps4PadInput();

    Ps4PadInput(const Ps4PadInput&) = delete;
    Ps4PadInput& operator=(const Ps4PadInput&) = delete;

    bool open(std::int32_t user_id);
    void close();
    bool poll(RawSandboxInput& out) override;

    bool is_open() const { return handle_ >= 0; }

private:
    static float stick_axis(std::uint8_t value);
    std::int32_t handle_ = -1;
};

} }
