#pragma once

#include "sandbox_input_adapter.hpp"

namespace sandbox { namespace game {

class IRawSandboxPad {
public:
    virtual ~IRawSandboxPad() = default;
    virtual bool poll(RawSandboxInput& out) = 0;
};

} }
