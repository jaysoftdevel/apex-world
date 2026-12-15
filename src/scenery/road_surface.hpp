#pragma once

#include "geometry.hpp"

namespace relay { class CityLayout; struct CityStreet; }

namespace relay::scenery {
struct Art;

inline constexpr float asphaltTileMetres=8.6f;

V3 asphaltUV(V3 p);
float asphaltTireWear(float laneOffset,float laneWidth);
Color asphaltFinish(V3 p,float wear,float shoulder,float rural,float drainage);
gfx::Vertex roadPaintVertex(V3 point,V3 normal,Color paint,float abrasion);
void paintStreetStrip(Art&,const CityLayout&,const CityStreet&,unsigned,float begin,float end,
                      float left,float right,Color,float abrasion);

struct AsphaltRepair {
    std::array<V3,4> corners;
    V3 low,high;
    float shade{};
};
std::vector<AsphaltRepair> planAsphaltRepairs(const CityLayout& city);
void projectAsphaltRepair(Mesh& out,std::span<const gfx::Vertex> pavement,const AsphaltRepair& repair);

} // namespace relay::scenery
