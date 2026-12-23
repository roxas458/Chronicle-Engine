#pragma once
#include <bx/math.h>
#include <algorithm>
#include <cmath>
namespace chronicle {
struct Camera {
    bx::Vec3 position{0.0f, 1.7f, 0.0f};
    float yaw=0.0f, pitch=0.0f, fov=70.0f;
    float nearPlane=0.1f, farPlane=2000.0f;
    void rotate(float dx, float dy) {
        yaw=std::remainder(yaw+dx, 6.283185307f);
        pitch=std::clamp(pitch+dy,-1.55334f,1.55334f);
    }
    bx::Vec3 forward() const {
        return {std::sin(yaw)*std::cos(pitch),std::sin(pitch),std::cos(yaw)*std::cos(pitch)};
    }
    void matrices(float* view,float* projection,float aspect,bool homogeneousDepth) const {
        const auto f=forward();
        const bx::Vec3 target{position.x+f.x,position.y+f.y,position.z+f.z};
        bx::mtxLookAt(view,position,target);
        bx::mtxProj(projection,fov,aspect,nearPlane,farPlane,homogeneousDepth);
    }
};
struct Transform {
    bx::Vec3 position{0,0,0}, rotation{0,0,0}, scale{1,1,1};
    void matrix(float* out) const {
        bx::mtxSRT(out,scale.x,scale.y,scale.z,rotation.x,rotation.y,rotation.z,position.x,position.y,position.z);
    }
};
}
