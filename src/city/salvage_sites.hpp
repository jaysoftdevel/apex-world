#pragma once

#include "track.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace relay::salvage_sites {
// Metres from the middle of the open gate. +X enters the site, +Z runs
// along the street. Only the fenced rectangle counts towards the pitch.
inline constexpr float depth=68.f,halfLength=52.5f,gateHalf=5.f;
inline constexpr int spaces=5;
inline constexpr float bayWidth=2.95f,bayDepth=5.6f;
struct Site {
    V3 gate;
    float streetDistance;
    unsigned seed;
    bool harbor;
    V3 at(float x,float y,float z) const { return gate+V3{x,y,z}; }
    V3 bay(int i) const { return at(-3.85f,0.f,7.8f+float(i)*bayWidth); }
    float field(V3 p) const {
        return std::max({gate.x-p.x,p.x-gate.x-depth,std::abs(p.z-gate.z)-halfLength});
    }
    float edge(V3 p) const {
        const float x=p.x-gate.x,z=p.z-gate.z;
        const float apron=std::max({-14.f-x,x-1.f,std::abs(z-5.f)-17.5f});
        // The throat flares into the public street. Overlap both joins,
        // keeping internal seams strictly below the zero contour.
        const float flare=std::clamp((-x-16.f)*.36f,0.f,2.4f);
        const float drive=std::max({-streetDistance-x,x+12.f,std::abs(z)-gateHalf-flare});
        return std::min({field(p),apron,drive});
    }
};
inline constexpr std::array yards{
    Site{{3608.f,1.48f,-3410.f},28.41f,71197u,true},  // Fallow Crescent
    Site{{-1282.f,35.f,3848.f},32.f,93383u,false}    // Northstar Drive
};
inline const Site* nearby(V3 p,float margin) {
    for (const auto& yard:yards)
        if (std::abs(p.z-yard.gate.z)<=halfLength+margin &&
            p.x>=yard.gate.x-yard.streetDistance-margin && p.x<=yard.gate.x+depth+margin) return &yard;
    return nullptr;
}
inline float edge(V3 p) {
    if (const auto* yard=nearby(p,16.f)) return yard->edge(p);
    return 100.f;
}
inline bool reserved(V3 p,float radius) {
    const auto* yard=nearby(p,radius);
    return yard && yard->edge(p)<=radius;
}
} // namespace relay::salvage_sites
