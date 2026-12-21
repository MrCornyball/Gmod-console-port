#include "ps4_precompiled_shaders.hpp"

#include <string.h>

namespace sandbox { namespace platform {

struct ShaderBlobAbi {
    const char* ident;
    uint8_t hash[16];
    uint64_t len;
    const uint8_t* code;
};

extern "C" ShaderBlobAbi scePrecompiledShaderEntries[];

bool Ps4PrecompiledShaders::find(const char* name, Ps4ShaderView& out) {
    out.bytes = nullptr;
    out.size = 0;
    if (!name || !name[0]) return false;

    for (const ShaderBlobAbi* entry = scePrecompiledShaderEntries;
         entry->ident != nullptr; ++entry) {
        if (strcmp(name, entry->ident) == 0) {
            if (!entry->code || entry->len == 0) return false;
            out.bytes = entry->code;
            out.size = entry->len;
            return true;
        }
    }
    return false;
}

bool Ps4PrecompiledShaders::create_texmap_program(
    const char* vertex_name, const char* fragment_name, Ps4PsslProgram& out) {
    destroy_program(out);
    Ps4ShaderView vertex{};
    Ps4ShaderView fragment{};
    if (!find(vertex_name, vertex) || !find(fragment_name, fragment) ||
        vertex.size > static_cast<uint64_t>(0x7fffffff) ||
        fragment.size > static_cast<uint64_t>(0x7fffffff)) return false;

    // Ignore stale errors from earlier renderer work so this operation reports only
    // failures caused by creating or loading this shader program.
    while (glGetError() != GL_NO_ERROR) {}

    const GLuint vertex_id = glCreateShader(GL_VERTEX_SHADER);
    if (!vertex_id) return false;
    const GLuint fragment_id = glCreateShader(GL_FRAGMENT_SHADER);
    if (!fragment_id) {
        glDeleteShader(vertex_id);
        return false;
    }
    const GLuint program = glCreateProgram();
    if (!program) {
        glDeleteShader(vertex_id);
        glDeleteShader(fragment_id);
        return false;
    }

    glShaderBinary(1, &vertex_id, 0, vertex.bytes,
                   static_cast<GLsizei>(vertex.size));
    bool ok = glGetError() == GL_NO_ERROR;
    GLint compiled = GL_FALSE;
    if (ok) {
        glGetShaderiv(vertex_id, GL_COMPILE_STATUS, &compiled);
        ok = glGetError() == GL_NO_ERROR && compiled == GL_TRUE;
    }
    if (ok) {
        glShaderBinary(1, &fragment_id, 0, fragment.bytes,
                       static_cast<GLsizei>(fragment.size));
        ok = glGetError() == GL_NO_ERROR;
    }
    if (ok) {
        glGetShaderiv(fragment_id, GL_COMPILE_STATUS, &compiled);
        ok = glGetError() == GL_NO_ERROR && compiled == GL_TRUE;
    }
    if (ok) {
        glAttachShader(program, vertex_id);
        ok = glGetError() == GL_NO_ERROR;
    }
    if (ok) {
        glAttachShader(program, fragment_id);
        ok = glGetError() == GL_NO_ERROR;
    }
    if (ok) {
        glLinkProgram(program);
        ok = glGetError() == GL_NO_ERROR;
    }

    GLint linked = GL_FALSE;
    if (ok) {
        glGetProgramiv(program, GL_LINK_STATUS, &linked);
        ok = glGetError() == GL_NO_ERROR && linked == GL_TRUE;
    }

    GLint position = -1;
    GLint model_view = -1;
    GLint projection = -1;
    GLint texture_matrix = -1;
    GLint sampler = -1;
    GLint opacity = -1;
    if (ok) {
        position = glGetAttribLocation(program, "a_vertex");
        model_view = glGetUniformLocation(program, "u_modelViewMatrix");
        projection = glGetUniformLocation(program, "u_projectionMatrix");
        texture_matrix = glGetUniformLocation(program, "u_textureSpaceMatrix");
        sampler = glGetUniformLocation(program, "s_sampler");
        opacity = glGetUniformLocation(program, "u_opacity");
        ok = glGetError() == GL_NO_ERROR && position >= 0 &&
             model_view >= 0 && projection >= 0 && texture_matrix >= 0 &&
             sampler >= 0 && opacity >= 0;
    }

    glDeleteShader(vertex_id);
    glDeleteShader(fragment_id);
    if (!ok || glGetError() != GL_NO_ERROR) {
        glDeleteProgram(program);
        return false;
    }

    out.program = program;
    out.position_attribute = position;
    out.model_view_uniform = model_view;
    out.projection_uniform = projection;
    out.texture_matrix_uniform = texture_matrix;
    out.sampler_uniform = sampler;
    out.opacity_uniform = opacity;
    return true;
}


bool Ps4PrecompiledShaders::create_world_program(
    const char* vertex_name, const char* fragment_name, Ps4WorldPsslProgram& out) {
    destroy_world_program(out);
    Ps4ShaderView vertex{};
    Ps4ShaderView fragment{};
    if (!find(vertex_name, vertex) || !find(fragment_name, fragment) ||
        vertex.size > static_cast<uint64_t>(0x7fffffff) ||
        fragment.size > static_cast<uint64_t>(0x7fffffff)) return false;

    while (glGetError() != GL_NO_ERROR) {}
    const GLuint vertex_id = glCreateShader(GL_VERTEX_SHADER);
    if (!vertex_id) return false;
    const GLuint fragment_id = glCreateShader(GL_FRAGMENT_SHADER);
    if (!fragment_id) {
        glDeleteShader(vertex_id);
        return false;
    }
    const GLuint program = glCreateProgram();
    if (!program) {
        glDeleteShader(vertex_id);
        glDeleteShader(fragment_id);
        return false;
    }

    glShaderBinary(1, &vertex_id, 0, vertex.bytes,
                   static_cast<GLsizei>(vertex.size));
    bool ok = glGetError() == GL_NO_ERROR;
    GLint compiled = GL_FALSE;
    if (ok) {
        glGetShaderiv(vertex_id, GL_COMPILE_STATUS, &compiled);
        ok = glGetError() == GL_NO_ERROR && compiled == GL_TRUE;
    }
    if (ok) {
        glShaderBinary(1, &fragment_id, 0, fragment.bytes,
                       static_cast<GLsizei>(fragment.size));
        ok = glGetError() == GL_NO_ERROR;
    }
    if (ok) {
        glGetShaderiv(fragment_id, GL_COMPILE_STATUS, &compiled);
        ok = glGetError() == GL_NO_ERROR && compiled == GL_TRUE;
    }
    if (ok) {
        glAttachShader(program, vertex_id);
        ok = glGetError() == GL_NO_ERROR;
    }
    if (ok) {
        glAttachShader(program, fragment_id);
        ok = glGetError() == GL_NO_ERROR;
    }
    if (ok) {
        glLinkProgram(program);
        ok = glGetError() == GL_NO_ERROR;
    }
    GLint linked = GL_FALSE;
    if (ok) {
        glGetProgramiv(program, GL_LINK_STATUS, &linked);
        ok = glGetError() == GL_NO_ERROR && linked == GL_TRUE;
    }

    GLint position = -1;
    GLint view = -1;
    GLint projection = -1;
    GLint color = -1;
    if (ok) {
        position = glGetAttribLocation(program, "a_position");
        view = glGetUniformLocation(program, "u_view");
        projection = glGetUniformLocation(program, "u_projection");
        color = glGetUniformLocation(program, "u_color");
        ok = glGetError() == GL_NO_ERROR && position >= 0 &&
             view >= 0 && projection >= 0 && color >= 0;
    }

    glDeleteShader(vertex_id);
    glDeleteShader(fragment_id);
    if (!ok || glGetError() != GL_NO_ERROR) {
        glDeleteProgram(program);
        return false;
    }

    out.program = program;
    out.position_attribute = position;
    out.view_uniform = view;
    out.projection_uniform = projection;
    out.color_uniform = color;
    return true;
}

void Ps4PrecompiledShaders::destroy_world_program(Ps4WorldPsslProgram& program) {
    if (program.program) glDeleteProgram(program.program);
    program = Ps4WorldPsslProgram{};
}

void Ps4PrecompiledShaders::destroy_program(Ps4PsslProgram& program) {
    if (program.program) glDeleteProgram(program.program);
    program = Ps4PsslProgram{};
}

} } // namespace sandbox::platform
