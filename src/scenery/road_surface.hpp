#pragma once

#include "geometry.hpp"

namespace relay::scenery {

inline constexpr float asphaltTileMetres=8.6f;

V3 asphaltUV(V3 p);
float asphaltTireWear(float laneOffset,float laneWidth);
Color asphaltFinish(V3 p,float wear,float shoulder,float rural);

} // namespace relay::scenery
