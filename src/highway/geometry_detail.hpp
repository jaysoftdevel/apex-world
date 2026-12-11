#pragma once

#include "highway.hpp"

namespace relay::highway_detail {

inline V3 rightOf(V3 direction) { return rf::normalized(rf::cross(V3{0,1,0},direction)); }

inline int cell(float value) { return int(std::floor(value/38.f)); }

inline float smoothUnit(float value) {
    const float t=rf::clamp(value);
    return t*t*(3.f-2.f*t);
}

inline V3 tangent(const HighwayStation& station,float direction=1.f) {
    return rf::cross(station.right,V3{0,1,0})*direction;
}

inline float closestStation(const HighwaySection& road,V3 point) {
    float best=std::numeric_limits<float>::infinity(),station=0.f;
    for (std::size_t i=1;i<road.stations.size();++i) {
        const auto& a=road.stations[i-1];
        const auto& b=road.stations[i];
        const auto span=b.center-a.center;
        const float t=rf::clamp(rf::dot(point-a.center,span)/rf::dot(span,span));
        const float gap=rf::flatDistance(point,rf::mix(a.center,b.center,t));
        if (gap<best) {
            best=gap;
            station=rf::mix(a.distance,b.distance,t);
        }
    }
    return station;
}

inline float relativeStation(const HighwaySection& road,float distance,float origin) {
    const float relative=distance-origin;
    return road.ring()?std::remainder(relative,road.length()):relative;
}

inline std::array<V3,4> footprint(const HighwaySection& road,unsigned i) {
    const auto& a=road.stations[i];
    const auto& b=road.stations[i+1];
    return {a.at(road.edge(a,-1.f)),b.at(road.edge(b,-1.f)),
        b.at(road.edge(b,1.f)),a.at(road.edge(a,1.f))};
}

inline std::pair<V3,V3> bounds(std::span<const V3> points) {
    V3 lo=points.front(),hi=lo;
    for (auto p:points) {
        lo.x=std::min(lo.x,p.x); lo.z=std::min(lo.z,p.z);
        hi.x=std::max(hi.x,p.x); hi.z=std::max(hi.z,p.z);
    }
    return {lo,hi};
}

} // namespace relay::highway_detail
