#pragma once
#include "track.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace relay::stadium {
inline constexpr V3 origin{-2021.f,38.2f,1894.f};
inline constexpr unsigned interchange=68;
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
// The Pad bounds reserve building-free land, while edge() cuts the actual
// oblique, 16 m wide driveway into the terrain and through the public kerb.
// Gate structures, lane paint and the route pin share these same sight lines.
struct Drive : Pad {
    unsigned lot;
    V3 gate,mouth,out;
    float length;
    std::string_view highway;
    static constexpr float halfWidth=8.f;
    float edge(V3 p) const {
        const auto d=p-gate;
        const float u=d.x*out.x+d.z*out.z,v=d.x*out.z-d.z*out.x;
        return std::max({std::abs(v)-halfWidth,-4.f-u,u-length-3.f});
    }
};
inline Drive approach(unsigned index,float gx,float gz,float x,float z,std::string_view highway) {
    const auto level=lots[index].level;
    const V3 gate{gx-2012.f,level,gz+1900.f},mouth{x-2012.f,level,z+1900.f};
    constexpr float pad=Drive::halfWidth+4.f;
    const auto bounds=site(std::min(gx,x)-pad,std::max(gx,x)+pad,
                           std::min(gz,z)-pad,std::max(gz,z)+pad,level);
    return {bounds,index,gate,mouth,rf::normalized(mouth-gate),rf::distance(gate,mouth),highway};
}
// Meet surface streets on the interchange side. Neither the elevated ring
// nor the buried expressway is a valid street-level driveway destination.
inline const std::array drives{
    approach(2,  26,-214,  48,-249,"M40"), // P1  Stadium Way towards South Exit
    approach(4,  97,-104, 158, -87,"M40"), // P2  Stadium Drive towards North entry
    approach(3, -14, 165,   7, 193,"M45"), // P3  Birchwood Way towards West Exit
    approach(5,-166,   0,-199,  -5,"M45"), // P4  Whitebarn at East Exit
    approach(7,-267, -36,-228,   8,"M45"), // P5  face East Exit across Whitebarn
    approach(8, 240, 112, 199, 163,"M45"), // P6  Birchwood Way towards West Exit
    approach(9, 217, 215, 169, 166,"M45"), // P7  opposite side of the same approach
    approach(10,-78, 382,-115, 231,"M45"), // P8  Whitebarn towards M5 express entry
    approach(11,-368,145,-335,  56,"M45"), // P9  Fern Hill to Willow Valley
    approach(12,-199,-327,-156,-277,"M40") // P10 Fern Hill towards Stadium Way
};
inline const V3 mainGate=drives.front().mouth;
inline bool nearby(V3 p,float pad=0.f) {
    return std::abs(p.x-origin.x)<413.f+pad && std::abs(p.z-origin.z-40.f)<510.f+pad;
}
template<typename Site,std::size_t N>
inline const Site& nearest(const std::array<Site,N>& pads,V3 p) {
    const Site* best=&pads.front();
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
