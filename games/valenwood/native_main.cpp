#include "engine/core/Application.hpp"
#include "engine/rendering/Renderer.hpp"
#include <cstdio>
#include "engine/core/FirstPersonController.hpp"
#include "engine/rendering/Mesh.hpp"
#include <algorithm>
int main() {
    try {
        chronicle::Application app("The Elder Scrolls Chronicles: Valenwood", 1280, 720);
        auto props = SDL_GetWindowProperties(app.window());
        auto hwnd = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
        if (!hwnd) throw std::runtime_error("Missing native window handle");
        int w=0,h=0;
        SDL_GetWindowSizeInPixels(app.window(), &w, &h);
        chronicle::Renderer renderer(hwnd, w, h);
        chronicle::Camera camera;
        chronicle::FirstPersonController controller;
        SDL_SetWindowRelativeMouseMode(app.window(), true);
        auto last = SDL_GetTicksNS();
        while (app.poll()) {
            auto now = SDL_GetTicksNS();
            float dt = std::min(float(now-last)*1e-9f,0.1f);
            last=now;
            if(SDL_GetKeyboardState(nullptr)[SDL_SCANCODE_ESCAPE]) break;
            controller.update(camera,dt);
            SDL_GetWindowSizeInPixels(app.window(), &w, &h);
            if (w > 0 && h > 0) { renderer.resize(w,h); float view[16],projection[16]; camera.matrices(view,projection,float(w)/float(h),bgfx::getCaps()->homogeneousDepth); bgfx::setViewTransform(0,view,projection); renderer.frame(); }
            else SDL_Delay(16);
        }
        return 0;
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); return 1; }
}
