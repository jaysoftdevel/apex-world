#pragma once

#include "city_layout.hpp"

namespace relay::airport {

inline bool throughParkway(const CityLayout& city,const CityJunction& node) {
    return std::ranges::count_if(node.streets,[&](unsigned arm) {
        return city.streets()[arm].dividedParkway();
    })==2;
}

inline float forkTrim(const CityJunction& node) { return node.radius+.68f; }

inline float medianSetback(const CityLayout& city,const CityJunction& node) {
    // At a four-arm fork the westbound slip crosses the centre of the
    // parkway. Leave the entire mouth and a vehicle overhang clear, even
    // where the two through sections share the same tangent.
    if (node.motorwayFork) return forkTrim(node)+3.6f;
    // Only carry concrete straight through a collinear, two-arm link.
    // Every branch needs a box free for vehicles crossing either divider.
    if (node.streets.size()!=2u) return std::max(32.f,node.radius+14.f);
    if (!throughParkway(city,node)) return 25.f;
    const auto& a=city.streets()[node.streets.front()];
    const auto& b=city.streets()[node.streets.back()];
    const auto outward=[&](const CityStreet& r) {
        const bool forward=&city.junctions()[r.junctions[0]]==&node;
        return r.heading(forward?0.f:r.length,forward);
    };
    return rf::dot(outward(a),outward(b))<-.999f?0.f:node.radius+4.f;
}

// Approximate a circular turn with a cubic. Its tangent length grows with
// deflection, so the sharp flyover turn does not pinch at the apex.
inline float forkControl(float chord,V3 incoming,V3 outgoing) {
    const float halfCosine=std::sqrt(rf::clamp(.5f+.5f*rf::dot(incoming,outgoing)));
    return chord*(2.f/3.f)/(1.f+halfCosine);
}

} // namespace relay::airport
