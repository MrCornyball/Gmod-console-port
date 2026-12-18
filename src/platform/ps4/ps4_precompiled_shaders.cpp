#include "ps4_precompiled_shaders.hpp"

#include <string.h>

namespace sandbox { namespace platform {

// Exported by libScePrecompiledShaders; the OpenOrbis Piglet sample uses
// this same table to locate retail-compatible PSSL shader binaries.
extern "C" Ps4ShaderBlob scePrecompiledShaderEntries[];

bool Ps4PrecompiledShaders::find(const char* name, Ps4ShaderView& out) {
    out.bytes = nullptr;
    out.size = 0;
    if (!name || !name[0]) return false;

    for (const Ps4ShaderBlob* entry = scePrecompiledShaderEntries;
         entry->name != nullptr; ++entry) {
        if (strcmp(name, entry->name) == 0) {
            if (!entry->bytes || entry->size == 0) return false;
            out.bytes = entry->bytes;
            out.size = entry->size;
            return true;
        }
    }
    return false;
}

} } // namespace sandbox::platform
