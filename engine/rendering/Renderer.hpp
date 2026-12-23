#pragma once
#include <bgfx/bgfx.h>
#include <cstdint>
#include <stdexcept>
namespace chronicle {
class Renderer {
    uint32_t width_, height_;
public:
    Renderer(void* nativeWindow, uint32_t width, uint32_t height)
        : width_(width), height_(height) {
        bgfx::Init init;
        init.type = bgfx::RendererType::Count;
        init.platformData.nwh = nativeWindow;
        init.resolution.width = width;
        init.resolution.height = height;
        init.resolution.reset = BGFX_RESET_VSYNC;
        if (!bgfx::init(init)) throw std::runtime_error("bgfx initialization failed");
        bgfx::setViewClear(0, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x203040ff, 1.0f, 0);
    }
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    ~Renderer() { bgfx::shutdown(); }
    void resize(uint32_t width, uint32_t height) {
        if (!width || !height || (width == width_ && height == height_)) return;
        width_ = width; height_ = height;
        bgfx::reset(width, height, BGFX_RESET_VSYNC);
    }
    void frame() {
        bgfx::setViewRect(0, 0, 0, bgfx::BackbufferRatio::Equal);
        bgfx::touch(0);
        bgfx::frame();
    }
};
}
