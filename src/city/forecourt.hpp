#pragma once

#include "city_layout.hpp"
#include <algorithm>
#include <cmath>

namespace relay::city_detail {

// Signed distance beyond the paved edge. A narrow street edge grows into a
// deeper public forecourt in the business district. Retain soft banks, rear
// gardens and the green areas outside town. The physics and mesh paths share it.
inline float forecourtEdge(const CityLayout& city,V3 p,float verge) {
    float edge=30.f;
    for (const auto& station:city.railway().stations()) {
        const auto delta=p-station.entrance;
        if (std::abs(delta.x)>27.f || std::abs(delta.z)>27.f) continue;
        const auto d=station.approach-station.entrance;
        if (d.x*d.x+d.z*d.z<.01f) continue;
        const auto forward=rf::normalized(V3{d.x,0,d.z});
        const auto right=rf::cross({0,1,0},forward);
        const float x=std::abs(rf::dot(delta,right))-12.5f;
        const float z=std::abs(rf::dot(delta,forward))-12.f;
        edge=std::min(edge,std::max({x,z,(x+z+3.f)*.707107f}));
    }
    if (verge>22.f || std::abs(p.x)>1650.f || std::abs(p.z)>1580.f) return edge;
    const float district=std::max(std::abs(p.x)-1340.f,std::abs(p.z)-1320.f);
    if (district>=0.f || city.landUse(p)!=LandUse::City) return edge;
    const float density=city.urbanDensity(p);
    const float reach=std::min(-district*.11f,4.2f+std::clamp((density-.34f)*2.f,0.f,1.f)*10.8f);
    const float bank=18.f-city.waterDistance(p.x,p.z);
    return std::min(edge,std::max(verge-reach,bank));
}
} // namespace relay::city_detail
