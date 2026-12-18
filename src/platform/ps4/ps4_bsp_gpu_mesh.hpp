#pragma once

#include <stdint.h>
#include <orbis/Pigletv2VSH.h>

#include "../../engine/bsp/bsp_map_loader.hpp"

namespace sandbox { namespace platform {

class Ps4BspGpuMesh {
public:
    Ps4BspGpuMesh() = default;
    ~Ps4BspGpuMesh();
    Ps4BspGpuMesh(const Ps4BspGpuMesh&) = delete;
    Ps4BspGpuMesh& operator=(const Ps4BspGpuMesh&) = delete;

    // Uploads the extracted world mesh. Source indices are narrowed only
    // after checking the vertex count and every index for GLES2 uint16 safety.
    bool upload(const bsp::ModelMesh& mesh, GLenum usage = GL_STATIC_DRAW);
    void destroy();

    // Draws with an already-linked program whose position attribute accepts
    // vec3/vec4 data. Matrix and fragment-shader setup remain caller-owned.
    bool draw(GLint position_attribute) const;

    bool ready() const { return vertex_buffer_ != 0 && index_buffer_ != 0; }
    GLsizei index_count() const { return index_count_; }

private:
    GLuint vertex_buffer_ = 0;
    GLuint index_buffer_ = 0;
    GLsizei index_count_ = 0;
};

} } // namespace sandbox::platform
