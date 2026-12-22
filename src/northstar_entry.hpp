#pragma once

#include "airport.hpp"
#include "northstar.hpp"

namespace relay::northstar {

// +X is west. The two arms swing outside the canopy and meet at the
// centreline. The pedestals sit on the footways, outside the full road width.
inline constexpr float gateStation=407.f;
inline constexpr V3 entryPoint(float x,float y,float z) {
    return {origin.x+x,origin.y+y,origin.z+z};
}
inline constexpr std::array entryArms{
    airport::Barrier{entryPoint(gateStation,1.10f,62.76f),{0,0,1},{-1,0,0},7.12f},
    airport::Barrier{entryPoint(gateStation,1.10f,77.24f),{0,0,-1},{1,0,0},7.12f}
};
inline constexpr V3 visitorArrival=entryPoint(438.f,0.f,66.5f);

inline bool gateSensor(const airport::Barrier& arm,V3 position,V3 velocity) {
    const auto delta=position-arm.hinge;
    const float across=rf::dot(delta,arm.arm),along=rf::dot(delta,arm.approach);
    if (std::abs(delta.y)>3.f || across< -1.45f || across>arm.length+1.6f) return false;
    // Keep an occupied lane clear even if a car stops or reverses. Approach
    // speed buys extra lead time, without reacting to the parallel ring road.
    const float closing=std::max(0.f,rf::dot(velocity,arm.approach));
    return along>=-std::clamp(7.f+.90f*closing,20.f,42.f) && along<=8.f;
}

} // namespace relay::northstar
