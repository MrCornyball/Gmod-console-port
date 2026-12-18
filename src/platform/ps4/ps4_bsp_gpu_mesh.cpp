#include "ps4_bsp_gpu_mesh.hpp"

#include <limits>
#include <vector>

namespace sandbox { namespace platform {

Ps4BspGpuMesh::~Ps4BspGpuMesh() { destroy(); }

bool Ps4BspGpuMesh::upload(const bsp::ModelMesh& mesh, GLenum usage) {
    if (mesh.vertices.empty() || mesh.indices.empty() ||
        mesh.vertices.size() > 65535u ||
        mesh.indices.size() > static_cast<size_t>(std::numeric_limits<GLsizei>::max())) {
        return false;
    }

    std::vector<uint16_t> indices;
    indices.reserve(mesh.indices.size());
    for (uint32_t index : mesh.indices) {
        if (index >= mesh.vertices.size() || index > 65535u) return false;
        indices.push_back(static_cast<uint16_t>(index));
    }

    if (ready()) {
        glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer_);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(mesh.vertices.size() * sizeof(bsp::Vec3)),
                     mesh.vertices.data(), usage);
        bool ok = glGetError() == GL_NO_ERROR;
        if (ok) {
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer_);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                         static_cast<GLsizeiptr>(indices.size() * sizeof(uint16_t)),
                         indices.data(), usage);
            ok = glGetError() == GL_NO_ERROR;
        }
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        if (ok) index_count_ = static_cast<GLsizei>(indices.size());
        return ok;
    }

    GLuint new_vertex_buffer = 0;
    GLuint new_index_buffer = 0;
    glGenBuffers(1, &new_vertex_buffer);
    if (glGetError() != GL_NO_ERROR || !new_vertex_buffer) return false;
    glGenBuffers(1, &new_index_buffer);
    if (glGetError() != GL_NO_ERROR || !new_index_buffer) {
        glDeleteBuffers(1, &new_vertex_buffer);
        return false;
    }

    glBindBuffer(GL_ARRAY_BUFFER, new_vertex_buffer);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(mesh.vertices.size() * sizeof(bsp::Vec3)),
                 mesh.vertices.data(), usage);
    bool ok = glGetError() == GL_NO_ERROR;

    if (ok) {
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, new_index_buffer);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(indices.size() * sizeof(uint16_t)),
                     indices.data(), usage);
        ok = glGetError() == GL_NO_ERROR;
    }

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    if (!ok) {
        glDeleteBuffers(1, &new_vertex_buffer);
        glDeleteBuffers(1, &new_index_buffer);
        return false;
    }

    destroy();
    vertex_buffer_ = new_vertex_buffer;
    index_buffer_ = new_index_buffer;
    index_count_ = static_cast<GLsizei>(indices.size());
    return true;
}

void Ps4BspGpuMesh::destroy() {
    if (vertex_buffer_) glDeleteBuffers(1, &vertex_buffer_);
    if (index_buffer_) glDeleteBuffers(1, &index_buffer_);
    vertex_buffer_ = 0;
    index_buffer_ = 0;
    index_count_ = 0;
}

bool Ps4BspGpuMesh::draw(GLint position_attribute) const {
    if (!ready() || position_attribute < 0 || index_count_ <= 0) return false;

    glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer_);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer_);
    glEnableVertexAttribArray(static_cast<GLuint>(position_attribute));
    glVertexAttribPointer(static_cast<GLuint>(position_attribute), 3, GL_FLOAT,
                          GL_FALSE, sizeof(bsp::Vec3), nullptr);
    bool ok = glGetError() == GL_NO_ERROR;
    if (ok) {
        glDrawElements(GL_TRIANGLES, index_count_, GL_UNSIGNED_SHORT, nullptr);
        ok = glGetError() == GL_NO_ERROR;
    }
    glDisableVertexAttribArray(static_cast<GLuint>(position_attribute));
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    return ok && glGetError() == GL_NO_ERROR;
}

} } // namespace sandbox::platform
