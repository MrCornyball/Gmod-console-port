#pragma once

#include <stdint.h>
#include <orbis/Pigletv2VSH.h>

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

struct Ps4WorldPsslProgram {
    GLuint program = 0;
    GLint position_attribute = -1;
    GLint view_uniform = -1;
    GLint projection_uniform = -1;
    GLint color_uniform = -1;
};

struct Ps4PsslProgram {
    GLuint program = 0;
    GLint position_attribute = -1;
    GLint model_view_uniform = -1;
    GLint projection_uniform = -1;
    GLint texture_matrix_uniform = -1;
    GLint sampler_uniform = -1;
    GLint opacity_uniform = -1;
};

class Ps4PrecompiledShaders {
public:
    // The precompiled module must be loaded before lookup.
    static bool find(const char* name, Ps4ShaderView& out);

    // Creates a linked Piglet program from exact precompiled PSSL names.
    // The returned program is owned by the caller and must be destroyed
    // while the EGL context is current.
    static bool create_texmap_program(const char* vertex_name,
                                      const char* fragment_name,
                                      Ps4PsslProgram& out);
    static bool create_world_program(const char* vertex_name,
                                     const char* fragment_name,
                                     Ps4WorldPsslProgram& out);
    static void destroy_world_program(Ps4WorldPsslProgram& program);
    static void destroy_program(Ps4PsslProgram& program);
};

} } // namespace sandbox::platform
