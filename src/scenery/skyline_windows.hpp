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
    // The corner between cells is black with linear filtering and repeat addressing.
    for (auto& vertex:vertices) vertex.u=vertex.v=0.f;
}

} // namespace relay::scenery
