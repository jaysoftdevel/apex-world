#pragma once

namespace relay::southern {

inline constexpr float signX=-2850.f,signZ=-2770.f;
inline constexpr float summitX=-3290.f,summitZ=-3040.f;

// The uplands are beyond the southern beltway and west of the valley river.
inline bool inHills(float x,float z) {
    return x<-1500.f && z<-1730.f && x+z<-4310.f;
}

float grade(float x,float z,float original);
float uplands(float x,float z,float original);

} // namespace relay::southern
