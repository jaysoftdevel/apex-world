#pragma once

#include "geometry.hpp"
#include <optional>

namespace relay { class CityLayout; struct CityStreet; }

namespace relay::scenery {
struct Art;

inline constexpr float asphaltTileMetres=8.6f;
inline constexpr float manholeSpan=1.18f;
inline constexpr float inlayMargin=4.f/256.f;
inline constexpr bool ventedCasting(unsigned tile) { return tile==1u || tile==3u; }

V3 asphaltUV(V3 p);
// Pavement-projected decks have no need for texture UVs. Supply a linear
// lateral distance in lanes instead, so the two tyre runs survive even a
// single polygon across a six-lane span. Positive V denotes a divided
// deck. The fraction locates the median including its inside shoulders.
// The reserved band is far outside the city's metre-projected UV range.
inline UV deckLaneCoordinates(float across,float width,float crown,unsigned lanes,bool divided) {
    const float extent=divided?crown/width:float(lanes);
    return {(divided?across:across+crown)/width,(divided?1.f:-1.f)*(4096.f+extent)};
}
float asphaltTireWear(float laneOffset,float laneWidth);
Color asphaltFinish(V3 p,float wear,float shoulder,float rural,float drainage,float surfaceAge=0.f);
gfx::Vertex roadPaintVertex(V3 point,V3 normal,Color paint,float abrasion);
void paintStreetStrip(Art&,const CityLayout&,const CityStreet&,unsigned,float begin,float end,
                      float left,float right,Color,float abrasion);

struct AsphaltRepair {
    std::array<V3,4> corners;
    V3 low,high;
    float shade{};
    // Four castings occupy the top row. Twelve fracture patterns use the rest.
    unsigned atlasTile=~0u;
    bool manhole() const { return atlasTile<4u; }
    bool inlay() const { return atlasTile!=~0u; }
};
std::vector<AsphaltRepair> planAsphaltRepairs(const CityLayout& city);
void projectAsphaltRepair(Mesh& out,std::span<const gfx::Vertex> pavement,const AsphaltRepair& repair);
std::optional<V3> projectedManholeVent(std::span<const gfx::Vertex> inlay,const AsphaltRepair& repair);

} // namespace relay::scenery
