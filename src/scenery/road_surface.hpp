#pragma once

#include "geometry.hpp"

namespace relay { class CityLayout; }

namespace relay::scenery {

inline constexpr float asphaltTileMetres=8.6f;

V3 asphaltUV(V3 p);
float asphaltTireWear(float laneOffset,float laneWidth);
Color asphaltFinish(V3 p,float wear,float shoulder,float rural,float drainage);
gfx::Vertex roadPaintVertex(V3 point,V3 normal,Color paint,float abrasion);

struct AsphaltRepair {
    std::array<V3,4> corners;
    V3 low,high;
    float shade{};
};
std::vector<AsphaltRepair> planAsphaltRepairs(const CityLayout& city);
void projectAsphaltRepair(Mesh& out,std::span<const gfx::Vertex> pavement,const AsphaltRepair& repair);

} // namespace relay::scenery
