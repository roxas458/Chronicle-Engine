#pragma once
#include <bgfx/bgfx.h>
#include <cstdint>
#include <stdexcept>
namespace chronicle {
struct Vertex { float x,y,z; uint32_t color; };
class Mesh {
    bgfx::VertexBufferHandle vertices_=BGFX_INVALID_HANDLE;
    bgfx::IndexBufferHandle indices_=BGFX_INVALID_HANDLE;
public:
    Mesh(const Vertex* v,uint32_t count,const uint16_t* i,uint32_t indexCount) {
        if(!v || !i || !count || !indexCount) throw std::invalid_argument("Empty mesh");
        bgfx::VertexLayout layout;
        layout.begin().add(bgfx::Attrib::Position,3,bgfx::AttribType::Float)
            .add(bgfx::Attrib::Color0,4,bgfx::AttribType::Uint8,true).end();
        vertices_=bgfx::createVertexBuffer(bgfx::copy(v,count*sizeof(Vertex)),layout);
        indices_=bgfx::createIndexBuffer(bgfx::copy(i,indexCount*sizeof(uint16_t)));
        if(!bgfx::isValid(vertices_) || !bgfx::isValid(indices_)) {
            release(); throw std::runtime_error("Mesh allocation failed");
        }
    }
    Mesh(const Mesh&)=delete;
    Mesh& operator=(const Mesh&)=delete;
    ~Mesh(){release();}
    void bind() const {bgfx::setVertexBuffer(0,vertices_);bgfx::setIndexBuffer(indices_);}
private:
    void release(){
        if(bgfx::isValid(vertices_)) bgfx::destroy(vertices_);
        if(bgfx::isValid(indices_)) bgfx::destroy(indices_);
    }
};
}
