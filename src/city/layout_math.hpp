#pragma once

#include "city_layout.hpp"

namespace relay::survey {
struct Point;
}

namespace relay::city_detail {

inline float smooth(float x) {
    const float t=rf::clamp(x);
    return t*t*(3.f-2.f*t);
}

float terrainProfile(float x,float z);
float districtDensity(V3 position,survey::Point site,float width,float length);
float centralDensity(V3 position);
float segmentDistance(V3 point,V3 a,V3 b);
bool nearRampRunway(V3 a,V3 b,std::span<const std::vector<V3>> runways,float clearance);
bool inside(V3 point,std::span<const V3> shape);
V3 riverSpline(V3 a,V3 b,V3 c,V3 d,float t);
float random01(unsigned n);
SurfaceContact baseContact(Surface surface);
SurfaceContact blend(const SurfaceContact& a,const SurfaceContact& b,float t);

} // namespace relay::city_detail
