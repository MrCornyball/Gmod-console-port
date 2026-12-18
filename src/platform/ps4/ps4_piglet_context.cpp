#include "ps4_piglet_context.hpp"

#include <orbis/libkernel.h>

#include <string>

namespace sandbox { namespace platform {

Ps4PigletContext::~Ps4PigletContext() {
    shutdown();
}

bool Ps4PigletContext::load_modules() {
    const char* sandbox_word = sceKernelGetFsSandboxRandomWord();
    if (!sandbox_word) return false;
    const std::string prefix = std::string("/") + sandbox_word + "/common/lib/";
    const std::string piglet_path = prefix + "libScePigletv2VSH.sprx";
    const std::string shaders_path = prefix + "libScePrecompiledShaders.sprx";
    int module_start = 0;

    piglet_module_ = sceKernelLoadStartModule(
        piglet_path.c_str(), 0, nullptr, 0, nullptr, &module_start);
    if (piglet_module_ < ORBIS_OK) {
        piglet_module_ = -1;
        return false;
    }

    shader_module_ = sceKernelLoadStartModule(
        shaders_path.c_str(), 0, nullptr, 0, nullptr, &module_start);
    if (shader_module_ < ORBIS_OK) {
        shader_module_ = -1;
        unload_modules();
        return false;
    }
    return true;
}

void Ps4PigletContext::unload_modules() {
    int module_stop = 0;
    if (shader_module_ >= 0) {
        sceKernelStopUnloadModule(shader_module_, 0, nullptr, 0, nullptr, &module_stop);
        shader_module_ = -1;
    }
    if (piglet_module_ >= 0) {
        sceKernelStopUnloadModule(piglet_module_, 0, nullptr, 0, nullptr, &module_stop);
        piglet_module_ = -1;
    }
}

bool Ps4PigletContext::initialize(int width, int height) {
    if (ready() || width < 320 || height < 240 || width > 3840 || height > 2160)
        return false;
    width_ = width;
    height_ = height;
    if (!load_modules()) {
        shutdown();
        return false;
    }

    OrbisPglConfig pgl_config{};
    pgl_config.size = sizeof(pgl_config);
    pgl_config.flags = ORBIS_PGL_FLAGS_USE_COMPOSITE_EXT |
                       ORBIS_PGL_FLAGS_USE_FLEXIBLE_MEMORY | 0x60;
    pgl_config.processOrder = 1;
    pgl_config.systemSharedMemorySize = 250u * 1024u * 1024u;
    pgl_config.videoSharedMemorySize = 512u * 1024u * 1024u;
    pgl_config.maxMappedFlexibleMemory = 170u * 1024u * 1024u;
    pgl_config.drawCommandBufferSize = 1u * 1024u * 1024u;
    pgl_config.lcueResourceBufferSize = 1u * 1024u * 1024u;
    pgl_config.dbgPosCmd_0x40 = width;
    pgl_config.dbgPosCmd_0x44 = height;
    pgl_config.dbgPosCmd_0x48 = 0;
    pgl_config.dbgPosCmd_0x4C = 0;
    pgl_config.unk_0x5C = 2;
    if (!scePigletSetConfigurationVSH(&pgl_config)) {
        shutdown();
        return false;
    }

    display_ = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display_ == EGL_NO_DISPLAY) {
        shutdown();
        return false;
    }

    EGLint major = 0;
    EGLint minor = 0;
    if (!eglInitialize(display_, &major, &minor) ||
        !eglBindAPI(EGL_OPENGL_ES_API)) {
        shutdown();
        return false;
    }

    const EGLint attributes[] = {
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24, EGL_STENCIL_SIZE, 8,
        EGL_SAMPLE_BUFFERS, 0, EGL_SAMPLES, 0,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_NONE
    };
    EGLConfig config = nullptr;
    EGLint config_count = 0;
    if (!eglChooseConfig(display_, attributes, &config, 1, &config_count) ||
        config_count < 1) {
        shutdown();
        return false;
    }

    const OrbisPglWindow window = {
        0, static_cast<khronos_uint32_t>(width),
        static_cast<khronos_uint32_t>(height)
    };
    const EGLint surface_attributes[] = {
        EGL_RENDER_BUFFER, EGL_BACK_BUFFER, EGL_NONE
    };
    surface_ = eglCreateWindowSurface(display_, config, &window, surface_attributes);
    if (surface_ == EGL_NO_SURFACE) {
        shutdown();
        return false;
    }

    const EGLint context_attributes[] = {
        EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE
    };
    context_ = eglCreateContext(display_, config, EGL_NO_CONTEXT, context_attributes);
    if (context_ == EGL_NO_CONTEXT ||
        !eglMakeCurrent(display_, surface_, surface_, context_) ||
        !eglSwapInterval(display_, 1)) {
        shutdown();
        return false;
    }

    glViewport(0, 0, width_, height_);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);
    if (glGetError() != GL_NO_ERROR) {
        shutdown();
        return false;
    }
    return true;
}

bool Ps4PigletContext::present() {
    return ready() && eglSwapBuffers(display_, surface_) == EGL_TRUE;
}

void Ps4PigletContext::shutdown() {
    if (display_ != EGL_NO_DISPLAY) {
        if (context_ != EGL_NO_CONTEXT) {
            eglMakeCurrent(display_, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        }
        if (surface_ != EGL_NO_SURFACE) {
            eglDestroySurface(display_, surface_);
            surface_ = EGL_NO_SURFACE;
        }
        if (context_ != EGL_NO_CONTEXT) {
            eglDestroyContext(display_, context_);
            context_ = EGL_NO_CONTEXT;
        }
        eglTerminate(display_);
        display_ = EGL_NO_DISPLAY;
    }
    unload_modules();
    width_ = 0;
    height_ = 0;
}

} } // namespace sandbox::platform
