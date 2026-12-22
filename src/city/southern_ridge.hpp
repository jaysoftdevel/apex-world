#pragma once

namespace relay::southern {

inline constexpr float signX=-3264.f,signZ=-2810.f;
inline constexpr float lookoutX=-3081.f,lookoutZ=-2785.f;
inline constexpr float summitX=-4292.f,summitZ=-4247.f;

// On the north-up map, east is -X and south is -Z.
inline bool inHills(float x,float z) {
    return x<-1500.f && z<-1730.f && x+z<-4310.f;
}

float grade(float x,float z,float original);
float uplands(float x,float z,float original);

} // namespace relay::southern
