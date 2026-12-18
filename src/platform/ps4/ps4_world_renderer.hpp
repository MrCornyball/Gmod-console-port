#pragma once

#include "ps4_bsp_gpu_mesh.hpp"

namespace sandbox { namespace platform {

struct Ps4WorldCamera {
    float eye[3] = {0.0f, 0.0f, 0.0f};
    float forward[3] = {1.0f, 0.0f, 0.0f};
    float up[3] = {0.0f, 0.0f, 1.0f};
    float vertical_fov_radians = 1.04719755f;
    float aspect_ratio = 16.0f / 9.0f;
    float near_plane = 1.0f;
    float far_plane = 32768.0f;
};

struct Ps4WorldShader {
    GLuint program = 0;
    GLint position_attribute = -1;
    GLint view_uniform = -1;
    GLint projection_uniform = -1;
    GLint color_uniform = -1; // Optional; negative means shader supplies its own color.
};

class Ps4WorldRenderer {
public:
    // Builds column-major OpenGL view/projection matrices from a camera.
    static bool build_camera_matrices(const Ps4WorldCamera& camera,
                                      float view[16], float projection[16]);

    // Draws the uploaded BSP mesh using a caller-provided, compatible 3D
    // PSSL program. This deliberately does not select the sample 2D texmap
    // shaders or assume their vertex contract is suitable for world geometry.
    bool draw(const Ps4BspGpuMesh& mesh, const Ps4WorldShader& shader,
              const Ps4WorldCamera& camera, const float color[4]) const;
};

} } // namespace sandbox::platform
