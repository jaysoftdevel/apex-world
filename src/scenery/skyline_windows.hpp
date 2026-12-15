#pragma once

#include "geometry.hpp"

namespace relay::scenery {

inline constexpr int skylineWindowCells=16;
inline constexpr int skylineWindowCellPixels=4;
// Keep the full mask resident even with the 64-pixel texture limit of the lowest preset.
inline constexpr int skylineWindowMaskEdge=skylineWindowCells*skylineWindowCellPixels;
inline constexpr int skylineColorEdge=skylineWindowCells*16;
inline constexpr Color skylineWindowRadiance{1.95f,1.95f,1.95f,1.f};

std::vector<unsigned char> makeSkylineWindowMask();
std::vector<unsigned char> makeSkylineColorMap();

inline void clearSkylineWindowUvs(std::span<gfx::Vertex> vertices) {
    // The corner between cells is black with linear filtering and repeat addressing.
    for (auto& vertex:vertices) vertex.u=vertex.v=0.f;
}

} // namespace relay::scenery
