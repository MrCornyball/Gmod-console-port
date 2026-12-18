#pragma once

#include <stdint.h>

namespace sandbox { namespace platform {

struct Ps4ShaderBlob {
    const char* name;
    uint8_t hash[16];
    uint64_t size;
    const uint8_t* bytes;
};

struct Ps4ShaderView {
    const uint8_t* bytes = nullptr;
    uint64_t size = 0;
};

class Ps4PrecompiledShaders {
public:
    // Looks up an exact entry in libScePrecompiledShaders. The module must
    // already be loaded and linked with -lScePrecompiledShaders.
    static bool find(const char* name, Ps4ShaderView& out);
};

} } // namespace sandbox::platform
