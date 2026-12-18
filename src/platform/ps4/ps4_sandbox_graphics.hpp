#pragma once

#include "ps4_piglet_context.hpp"
#include "ps4_bsp_gpu_mesh.hpp"
#include "ps4_precompiled_shaders.hpp"
#include "ps4_world_renderer.hpp"

#include "../../engine/bsp/bsp_map_loader.hpp"
#include "../../game/sandbox_game_loop.hpp"
#include "../../game/sandbox_world.hpp"

namespace sandbox { namespace platform {

// Owns the graphics resources for the first BSP world-rendering path.
// The shader names must already exist in scePrecompiledShaderEntries.
class Ps4SandboxGraphics {
public:
    Ps4SandboxGraphics() = default;
    ~Ps4SandboxGraphics();

    Ps4SandboxGraphics(const Ps4SandboxGraphics&) = delete;
    Ps4SandboxGraphics& operator=(const Ps4SandboxGraphics&) = delete;

    bool initialize(const bsp::MapAsset& map,
                    const char* vertex_shader_name,
                    const char* fragment_shader_name,
                    int width = 1280, int height = 720);
    bool render(const game::SandboxCamera& camera, const game::SandboxWorld& world);
    void shutdown();
    bool ready() const { return context_.ready() && mesh_.ready() && program_.program != 0; }

private:
    Ps4PigletContext context_;
    Ps4BspGpuMesh mesh_;
    Ps4BspGpuMesh prop_mesh_;
    Ps4WorldPsslProgram program_;
    Ps4WorldRenderer renderer_;
};

} } // namespace sandbox::platform
