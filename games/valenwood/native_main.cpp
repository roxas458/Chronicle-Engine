#include "engine/core/Application.hpp"
#include "engine/rendering/Renderer.hpp"
#include <cstdio>
int main() {
    try {
        chronicle::Application app("The Elder Scrolls Chronicles: Valenwood", 1280, 720);
        auto props = SDL_GetWindowProperties(app.window());
        auto hwnd = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
        if (!hwnd) throw std::runtime_error("Missing native window handle");
        int w=0,h=0;
        SDL_GetWindowSizeInPixels(app.window(), &w, &h);
        chronicle::Renderer renderer(hwnd, w, h);
        while (app.poll()) {
            SDL_GetWindowSizeInPixels(app.window(), &w, &h);
            if (w > 0 && h > 0) { renderer.resize(w,h); renderer.frame(); }
            else SDL_Delay(16);
        }
        return 0;
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); return 1; }
}
