#pragma once
#include <SDL3/SDL.h>
#include <stdexcept>
namespace chronicle {
class Application {
    SDL_Window* window_ = nullptr;
public:
    Application(const char* title, int width, int height) {
        if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD))
            throw std::runtime_error(SDL_GetError());
        window_ = SDL_CreateWindow(title, width, height, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
        if (!window_) {
            SDL_Quit();
            throw std::runtime_error("SDL window creation failed");
        }
    }
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;
    ~Application() { SDL_DestroyWindow(window_); SDL_Quit(); }
    SDL_Window* window() const noexcept { return window_; }
    bool poll() {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) return false;
        }
        return true;
    }
};
}
