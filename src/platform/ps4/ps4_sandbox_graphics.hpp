#pragma once

#include "ps4_piglet_context.hpp"
#include "ps4_bsp_gpu_mesh.hpp"
#include "ps4_precompiled_shaders.hpp"
#include "ps4_world_renderer.hpp"

#include "../../engine/bsp/bsp_map_loader.hpp"
#include "../../game/sandbox_game_loop.hpp"
#include "../../game/sandbox_session.hpp"
#include "../../game/sandbox_world.hpp"

namespace sandbox { namespace platform {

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
    bool render(const game::SandboxCamera& camera,
                const game::SandboxSession& session);
    void shutdown();
    bool ready() const { return context_.ready() && mesh_.ready() && program_.program != 0; }

private:
    Ps4PigletContext context_;
    Ps4BspGpuMesh mesh_;
    Ps4BspGpuMesh prop_mesh_;
    Ps4BspGpuMesh fallback_prop_mesh_;
    Ps4BspGpuMesh menu_panel_mesh_;
    Ps4BspGpuMesh menu_selection_mesh_;
    Ps4BspGpuMesh menu_text_mesh_;
    Ps4BspGpuMesh menu_preview_mesh_;
    Ps4WorldPsslProgram program_;
    Ps4WorldRenderer renderer_;
};

} } // namespace sandbox::platform
