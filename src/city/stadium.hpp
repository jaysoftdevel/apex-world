#pragma once
#include "track.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace relay::stadium {
inline constexpr V3 origin{-2021.f,38.2f,1894.f};
inline constexpr unsigned interchange=68;
inline constexpr V3 mainGate{-1986.f,37.f,1641.f};
inline constexpr float shellX=135.f,shellZ=122.f,roofX=143.f,roofZ=130.f;
inline constexpr int bays=80;
struct Stand { float x,z,base,rise; int rows; };
inline constexpr std::array stands{Stand{73,60,1.3f,.39f,22},
    Stand{93,80,12.2f,.48f,22},Stand{113,100,25.3f,.56f,25}};
inline constexpr float tread=.77f,seatPitch=.496f;
inline int rowSeats(int bay,int row,float span) {
    // Radial stairways and the five rows above each concourse tunnel stay clear.
    if (bay%5==2 && row>=3 && row<8) return 0;
    return std::max(0,int((span-(bay%2==0?1.40f:.12f))/seatPitch));
}
struct Pad {
    float x0,x1,z0,z1,level;
    float edge(V3 p) const { return std::max({x0-p.x,p.x-x1,z0-p.z,p.z-z1}); }
};
// Local survey metres relative to the original street grid. The building
// centre is offset from the parcel to leave room for the four gate plazas.
constexpr Pad site(float a,float b,float c,float d,float level=origin.y) {
    return {a-2012.f,b-2012.f,c+1900.f,d+1900.f,level};
}
// Overflow lots sit on separate terraces. Never flatten the public roads
// between them to the elevation of the pitch.
inline constexpr std::array lots{
    site(-114,100,-123,106),site(-160,123,-46,35),
    site(-60,82,-220,-100),site(-102,66,100,171),site(68,104,-165,-45),
    site(-170,-117,-19,19),site(-141,110,-69,76),
    site(-335,-211,-218,-30,43.f),site(172,309,1,118,35.6f),
    site(128,306,209,391,36.6f),site(-181,-35,376,540,34.8f),
    site(-414,-322,139,286,36.5f),site(-318,-80,-465,-321,42.f)
};
inline constexpr std::array drives{
    site(18,34,-262,-208),site(94,145,-152,-136),
    site(-22,-6,159,208),site(-202,-157,-13,3),
    site(-281,-265,-260,-204,43.f),site(232,248,106,162,35.6f),
    site(209,225,155,222,36.6f),site(-116,-100,237,390,34.8f),
    site(-376,-360,65,152,36.5f),site(-207,-191,-335,-261,42.f)
};
inline bool nearby(V3 p,float pad=0.f) {
    return std::abs(p.x-origin.x)<413.f+pad && std::abs(p.z-origin.z-40.f)<510.f+pad;
}
template<std::size_t N>
inline const Pad& nearest(const std::array<Pad,N>& pads,V3 p) {
    const Pad* best=&pads.front();
    float distance=best->edge(p);
    for (unsigned i=1;i<N;++i) {
        const float d=pads[i].edge(p);
        if (d<distance) { best=&pads[i]; distance=d; }
    }
    return *best;
}
inline float edge(V3 p) { return nearest(lots,p).edge(p); }
inline float access(V3 p) { return nearest(drives,p).edge(p); }
inline bool reserved(V3 p,float pad=0.f) {
    return nearby(p,pad) && std::min(edge(p),access(p))<pad;
}
} // namespace relay::stadium
