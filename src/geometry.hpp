#pragma once

#include <frontier/renderer.hpp>
#include <filesystem>
#include <functional>
#include <span>

namespace relay {
using rf::Color;
using rf::V3;
using rf::Mat4;
namespace gfx = rf::gfx;
using Mesh = std::vector<gfx::Vertex>;

struct UV { float u{}, v{}; };
struct MeshBuilder {
    Mesh vertices;
    void triangle(V3 a,V3 b,V3 c,Color color={},V3 face={},UV u={},UV v={},UV w={});
    void quad(V3 a,V3 b,V3 c,V3 d,Color color={},V3 face={},float repeatU=1,float repeatV=1);
    void smoothQuad(gfx::Vertex a,gfx::Vertex b,gfx::Vertex c,gfx::Vertex d);
    void box(const Mesh& unit,V3 center,V3 size,Color color={},float yaw=0);
    void add(const Mesh& unit,const Mat4& basis,Color color={});
    void beam(const Mesh& unit,V3 a,V3 b,float width,float depth,Color color={});
};
Mat4 objectBasis(V3 center,float yaw=0);
Color colored(Color a,float shade);
Color tint(Color a,Color b);
float random01(uint32_t seed);
}
