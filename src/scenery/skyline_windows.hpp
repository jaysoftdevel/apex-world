#pragma once

#include "geometry.hpp"

namespace relay::scenery {

// One resident atlas shared by every district. At the 64px texture limit
// the four corner bays still have two texels each to protect unlit roofs.
inline constexpr int skylineWindowCells=32;
inline constexpr int skylineWindowCellPixels=16;
inline constexpr int skylineWindowMaskEdge=skylineWindowCells*skylineWindowCellPixels;
inline constexpr int skylineColorEdge=skylineWindowMaskEdge;
inline constexpr Color skylineWindowRadiance{2.15f,2.15f,2.15f,1.f};

std::vector<unsigned char> makeSkylineWindowMask();
std::vector<unsigned char> makeSkylineColorMap();

inline void clearSkylineWindowUvs(std::span<gfx::Vertex> vertices) {
    // Keep an interior footprint in the unlit, white corner bay. A constant
    // zero UV degenerates the sampling gradients on solid industrial shells.
    for (auto& vertex:vertices) {
        const auto n=vertex.n;
        const auto p=vertex.p;
        const bool horizontal=std::abs(n.y)>.65f;
        const float u=horizontal || std::abs(n.z)>.65f?p.x:p.z;
        const float v=horizontal?p.z:p.y;
        vertex.u=(.5f+.31f*std::clamp(u/60.f,-1.f,1.f))/skylineWindowCells;
        vertex.v=(.3f+.35f*std::clamp(v/45.f,-.5f,1.f))/skylineWindowCells;
    }
}

} // namespace relay::scenery
