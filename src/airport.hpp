#pragma once

#include "track.hpp"

#include <optional>

namespace relay::airport {

struct Rectangle {
    float west,south,east,north;

    constexpr float width() const { return east-west; }
    constexpr float depth() const { return north-south; }
    constexpr V3 center() const { return {(west+east)*.5f,0.f,(south+north)*.5f}; }
    constexpr bool contains(V3 p,float margin=0.f) const {
        return p.x>=west-margin && p.x<=east+margin && p.z>=south-margin && p.z<=north+margin;
    }
    constexpr std::array<V3,4> corners() const {
        return {V3{west,0,south},V3{west,0,north},V3{east,0,north},V3{east,0,south}};
    }
    bool intersects(V3 a,V3 b,float margin=0.f) const;
};

inline constexpr std::string_view name="Glassport International Airport";
inline constexpr Rectangle boundary{1120,2250,3660,3650};
inline constexpr float grade=24.f;
inline constexpr float pavementLift=.080f;
inline constexpr float controlRoadZ=2440.f;
inline constexpr float airsideFenceZ=2748.f;
inline constexpr std::array approachAlignment{
    V3{458,0,3102}, V3{695,0,2965}, V3{855,0,2720}, V3{990,0,2476}, V3{1090,0,controlRoadZ}
};
bool reservesApproach(V3 point,float margin);
inline constexpr V3 arrival{1670,0,2634};
inline constexpr float southGateX=2340.f;
inline constexpr Rectangle parkwayReserve{970,2075,2370,2250};
inline constexpr unsigned interchange=35u;
inline constexpr std::string_view parkwayName="M3 Airport Parkway";
struct ParkingGarage {
    Rectangle building;
    Rectangle throat;
    std::string_view name;
};
inline constexpr std::array garages{
    ParkingGarage{{1778,2303,1922,2377},{1841,2377,1859,2388},"P1 TERMINAL PARKING"},
    ParkingGarage{{2425,2285,2601,2377},{2504,2377,2522,2388},"P2 TERMINAL PARKING"},
    ParkingGarage{{2700,2285,2876,2377},{2779,2377,2797,2388},"P3 LONG STAY"}
};
inline constexpr auto parking=garages.front().building;
inline constexpr Rectangle terminalA{1588,2653,1812,2718};
inline constexpr Rectangle terminalB{2120,2656,2300,2718};
inline constexpr float taxiSpine=2945.f,apronSpine=2884.f;
inline constexpr float departureTaxilane=1514.f,arrivalTaxilane=2348.f;
inline constexpr float westTurnoff=1313.f,eastTurnoff=2711.f;
inline constexpr Rectangle cargoHall{2945,2716,3105,2780};
inline constexpr V3 tower{2460,0,2682};

struct Runway {
    Rectangle pavement;
    std::string_view eastbound,westbound;
};
inline constexpr std::array runways{
    Runway{{1260,3038,3520,3086},"09R","27L"},
    Runway{{1260,3441,3520,3489},"09L","27R"}
};
inline constexpr std::array aprons{
    Rectangle{1480,2748,2410,2892}, Rectangle{2780,2775,3348,2930}
};
inline constexpr std::array taxiways{
    Rectangle{1270,2934,3510,2956}, Rectangle{1270,3325,3510,3347},
    Rectangle{1302,2956,1324,3325}, Rectangle{3468,2956,3490,3325},
    Rectangle{1302,3347,1324,3441}, Rectangle{3468,3347,3490,3441},
    Rectangle{2130,3079,2152,3325}, Rectangle{2700,2956,2722,3441},
    Rectangle{1503,2892,1525,2934}, Rectangle{2337,2892,2359,2934},
    Rectangle{1600,2892,1624,2934}, Rectangle{2141,2892,2165,2934},
    Rectangle{3000,2930,3024,2934}
};

enum class Pavement { Turf, Asphalt, Concrete };
Pavement pavementAt(V3 point);

// Pitches are measured upward from the closed position of the boom.
struct Barrier {
    V3 hinge,arm,approach;
    float length;
    V3 axis(float lift) const;
    Quat rotation(float lift) const;
    V3 center(float lift) const { return hinge+axis(lift)*(length*.5f); }
    bool requestsAccess(V3 position,float speed,float lift) const;
};
inline constexpr unsigned entryBarrierCount=4;
std::array<Barrier,entryBarrierCount> entryBarriers();
inline V3 boomHalfExtent(const Barrier& barrier) { return {.093f,.088f,barrier.length*.5f}; }

enum class LampType { Edge, Threshold, RunwayEnd, Taxi, Approach };
struct Lamp {
    V3 position;
    LampType type;
    unsigned sequence{};
};

float lampPulse(const Lamp&,double seconds);

} // namespace relay::airport
