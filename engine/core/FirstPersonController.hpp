#pragma once
#include <SDL3/SDL.h>
#include "engine/rendering/Camera.hpp"
#include <cmath>
namespace chronicle {
struct FirstPersonController {
    float speed=5.0f, sensitivity=0.002f;
    void update(Camera& camera,float dt) const {
        float dx=0,dy=0;
        SDL_GetRelativeMouseState(&dx,&dy);
        camera.rotate(dx*sensitivity,-dy*sensitivity);
        const bool* keys=SDL_GetKeyboardState(nullptr);
        float f=float(keys[SDL_SCANCODE_W])-float(keys[SDL_SCANCODE_S]);
        float r=float(keys[SDL_SCANCODE_D])-float(keys[SDL_SCANCODE_A]);
        float n=std::sqrt(f*f+r*r);
        if(n>0) {
            float step=speed*dt/n;
            camera.position.x+=(f*std::sin(camera.yaw)+r*std::cos(camera.yaw))*step;
            camera.position.z+=(f*std::cos(camera.yaw)-r*std::sin(camera.yaw))*step;
        }
    }
};
}
