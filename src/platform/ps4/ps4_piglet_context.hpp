#pragma once

#include <stdint.h>
#include <orbis/Pigletv2VSH.h>

namespace sandbox { namespace platform {

class Ps4PigletContext {
public:
    Ps4PigletContext() = default;
    ~Ps4PigletContext();

    Ps4PigletContext(const Ps4PigletContext&) = delete;
    Ps4PigletContext& operator=(const Ps4PigletContext&) = delete;

    bool initialize(int width = 1280, int height = 720);
    bool present();
    void shutdown();
    bool ready() const { return display_ != EGL_NO_DISPLAY &&
                                surface_ != EGL_NO_SURFACE &&
                                context_ != EGL_NO_CONTEXT; }

    int width() const { return width_; }
    int height() const { return height_; }

private:
    bool load_modules();
    void unload_modules();

    int32_t piglet_module_ = -1;
    int32_t shader_module_ = -1;
    EGLDisplay display_ = EGL_NO_DISPLAY;
    EGLSurface surface_ = EGL_NO_SURFACE;
    EGLContext context_ = EGL_NO_CONTEXT;
    int width_ = 0;
    int height_ = 0;
};

} } // namespace sandbox::platform
