#include "ps4_world_renderer.hpp"

#include <cmath>

namespace sandbox { namespace platform {
namespace {

bool normalize(float v[3]) {
    const float length_squared = v[0]*v[0] + v[1]*v[1] + v[2]*v[2];
    if (!std::isfinite(length_squared) || length_squared < 1.0e-12f) return false;
    const float inverse = 1.0f / std::sqrt(length_squared);
    v[0] *= inverse; v[1] *= inverse; v[2] *= inverse;
    return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
}

void cross(const float a[3], const float b[3], float out[3]) {
    out[0] = a[1]*b[2] - a[2]*b[1];
    out[1] = a[2]*b[0] - a[0]*b[2];
    out[2] = a[0]*b[1] - a[1]*b[0];
}

} // namespace

bool Ps4WorldRenderer::build_camera_matrices(const Ps4WorldCamera& camera,
                                             float view[16], float projection[16]) {
    if (!view || !projection) return false;
    for (float v : camera.eye) if (!std::isfinite(v)) return false;
    for (float v : camera.forward) if (!std::isfinite(v)) return false;
    for (float v : camera.up) if (!std::isfinite(v)) return false;
    if (!std::isfinite(camera.vertical_fov_radians) ||
        !std::isfinite(camera.aspect_ratio) ||
        !std::isfinite(camera.near_plane) || !std::isfinite(camera.far_plane) ||
        camera.vertical_fov_radians <= 0.05f || camera.vertical_fov_radians >= 3.0f ||
        camera.aspect_ratio <= 0.0f || camera.near_plane <= 0.0f ||
        camera.far_plane <= camera.near_plane) return false;

    float forward[3] = {camera.forward[0],camera.forward[1],camera.forward[2]};
    float up[3] = {camera.up[0],camera.up[1],camera.up[2]};
    if (!normalize(forward) || !normalize(up)) return false;
    float right[3];
    cross(forward, up, right);
    if (!normalize(right)) return false;
    cross(right, forward, up);
    if (!normalize(up)) return false;

    // Column-major look-at matrix, using a right-handed camera looking down -Z.
    view[0]=right[0]; view[1]=up[0]; view[2]=-forward[0]; view[3]=0.0f;
    view[4]=right[1]; view[5]=up[1]; view[6]=-forward[1]; view[7]=0.0f;
    view[8]=right[2]; view[9]=up[2]; view[10]=-forward[2]; view[11]=0.0f;
    view[12]=-(right[0]*camera.eye[0]+right[1]*camera.eye[1]+right[2]*camera.eye[2]);
    view[13]=-(up[0]*camera.eye[0]+up[1]*camera.eye[1]+up[2]*camera.eye[2]);
    view[14]=forward[0]*camera.eye[0]+forward[1]*camera.eye[1]+forward[2]*camera.eye[2];
    view[15]=1.0f;

    const float f = 1.0f / std::tan(camera.vertical_fov_radians * 0.5f);
    const float range = camera.near_plane - camera.far_plane;
    for (int i=0;i<16;++i) projection[i]=0.0f;
    projection[0]=f/camera.aspect_ratio;
    projection[5]=f;
    projection[10]=(camera.far_plane+camera.near_plane)/range;
    projection[11]=-1.0f;
    projection[14]=(2.0f*camera.far_plane*camera.near_plane)/range;
    return std::isfinite(projection[0]) && std::isfinite(projection[5]) &&
           std::isfinite(projection[10]) && std::isfinite(projection[14]);
}

bool Ps4WorldRenderer::draw(const Ps4BspGpuMesh& mesh, const Ps4WorldShader& shader,
                            const Ps4WorldCamera& camera, const float color[4]) const {
    if (!mesh.ready() || !shader.program || shader.position_attribute < 0 ||
        shader.view_uniform < 0 || shader.projection_uniform < 0) return false;
    if (shader.color_uniform >= 0) {
        if (!color) return false;
        for (int i=0;i<4;++i) if (!std::isfinite(color[i])) return false;
    }
    float view[16], projection[16];
    if (!build_camera_matrices(camera, view, projection)) return false;

    glUseProgram(shader.program);
    if (glGetError() != GL_NO_ERROR) return false;
    glUniformMatrix4fv(shader.view_uniform, 1, GL_FALSE, view);
    glUniformMatrix4fv(shader.projection_uniform, 1, GL_FALSE, projection);
    if (shader.color_uniform >= 0)
        glUniform4f(shader.color_uniform, color[0], color[1], color[2], color[3]);
    if (glGetError() != GL_NO_ERROR) return false;
    return mesh.draw(shader.position_attribute);
}

} } // namespace sandbox::platform
