#pragma once

#include "city_layout.hpp"

namespace relay::airport {

inline bool throughParkway(const CityLayout& city,const CityJunction& node) {
    return std::ranges::count_if(node.streets,[&](unsigned arm) {
        return city.streets()[arm].airportExpress;
    })==2;
}

inline float forkTrim(const CityJunction& node) { return node.radius+.68f; }

inline float medianSetback(const CityLayout& city,const CityJunction& node) {
    // At a four-arm fork the westbound slip crosses the centre of the
    // parkway. Leave the entire mouth and a vehicle overhang clear, even
    // where the two through sections share the same tangent.
    if (node.motorwayFork) return forkTrim(node)+3.6f;
    return throughParkway(city,node)?0.f:25.f;
}

// Approximate a circular turn with a cubic. Its tangent length grows with
// deflection, so the sharp flyover turn does not pinch at the apex.
inline float forkControl(float chord,V3 incoming,V3 outgoing) {
    const float halfCosine=std::sqrt(rf::clamp(.5f+.5f*rf::dot(incoming,outgoing)));
    return chord*(2.f/3.f)/(1.f+halfCosine);
}

} // namespace relay::airport
