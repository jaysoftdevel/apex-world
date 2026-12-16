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
inline constexpr V3 layoutOrigin{2390.f,0.f,2950.f}, worldOrigin{3010.f,0.f,3210.f};
inline constexpr float orientation=rf::pi/6.f;
constexpr V3 worldDirection(V3 v) { return {.8660254038f*v.x+.5f*v.z,v.y,-.5f*v.x+.8660254038f*v.z}; }
constexpr V3 toWorld(V3 v) {
    const auto d=worldDirection({v.x-layoutOrigin.x,v.y,v.z-layoutOrigin.z});
    return {worldOrigin.x+d.x,d.y,worldOrigin.z+d.z};
}
constexpr V3 toLocal(V3 v) {
    const float x=v.x-worldOrigin.x,z=v.z-worldOrigin.z;
    return {layoutOrigin.x+.8660254038f*x-.5f*z,v.y,layoutOrigin.z+.5f*x+.8660254038f*z};
}
constexpr std::array<V3,4> worldCorners(Rectangle area) {
    auto corners=area.corners();
    for (auto& vertex:corners) vertex=toWorld(vertex);
    return corners;
}
inline Mat4 worldFrame() {
    const auto shift=worldOrigin-worldDirection(layoutOrigin);
    return rf::compose(shift,{0.f,std::sin(orientation*.5f),0.f,std::cos(orientation*.5f)});
}
inline constexpr float grade=24.f;
inline constexpr float pavementLift=.080f;
inline constexpr float controlRoadZ=2440.f;
inline constexpr float airsideFenceZ=2748.f;
inline constexpr float airsideWest=1136.f,airsideEast=3604.f;
inline constexpr float westGateX=1170.5f,southGateZ=2421.5f;
inline constexpr float checkpointClearance=7.15f;
inline constexpr float terminalDropoffZ=2593.f;
inline constexpr Rectangle passengerPrecinct{1480,2612,2408,airsideFenceZ};
inline constexpr float publicParkingZ=2394.f,residentialSetback=200.f;
inline constexpr float hotelDriveZ=2380.6f,hotelDriveHalfWidth=3.45f;
inline constexpr float eventDriveZ=2370.5f,eventDriveEast=3176.f,eventDriveWest=3031.f;
inline constexpr Rectangle aviationGallery{3052.f,2292.f,3159.f,2343.f};
inline constexpr V3 compassPlaza{1946.f,0.f,2351.f};
inline constexpr Rectangle galleryForecourt{
    aviationGallery.west-11.f,aviationGallery.south-3.f,aviationGallery.east+11.f,eventDriveZ-5.50f};
inline constexpr std::string_view galleryName="Glassport Aviation Gallery",plazaName="Compass Plaza";
inline constexpr std::string_view raceCheckInRoad="Aviation Gallery Race Check-in";
// All positions are in the airport's local coordinate frame.
inline constexpr std::array outline{
    V3{1270,0,2250},V3{1580,0,2260},V3{1810,0,2265},V3{2035,0,2282},V3{2235,0,2260},
    V3{2470,0,2257},V3{2840,0,2250},V3{3110,0,2275},V3{3370,0,2294},V3{3515,0,2365},
    V3{3600,0,2520},V3{airsideEast,0,airsideFenceZ},V3{3618,0,2990},V3{3635,0,3200},V3{3598,0,3486},
    V3{3517,0,3600},V3{3200,0,3624},V3{2770,0,3596},V3{2480,0,3630},V3{2135,0,3618},
    V3{1760,0,3605},V3{1478,0,3645},V3{1250,0,3625},V3{1150,0,3525},V3{1127,0,3200},
    V3{1138,0,2990},V3{airsideWest,0,airsideFenceZ},V3{1124,0,2440},V3{1174,0,2318}
};
inline constexpr Rectangle siteBounds{1124,2250,3635,3645};
inline constexpr Rectangle accessZone{westGateX,southGateZ,3348.f,airsideFenceZ};
inline constexpr auto worldOutline=[] {
    auto points=outline;
    for (auto& vertex:points) vertex=toWorld(vertex);
    return points;
}();

bool contains(V3 position,float margin=0.f);
bool siteIntersects(V3 from,V3 to,float margin);
float siteGradeDistance(V3 local);
bool vehicleAccess(V3 position,bool authorized);
float parkingDriveWeight(V3 position);
inline constexpr std::array approachAlignment{
    V3{458,0,3102}, V3{774,0,3190}, V3{1120,0,3325}, V3{1403,0,3519}, toWorld({1090,0,controlRoadZ})
};
bool reservesApproach(V3 point,float margin);
inline constexpr V3 arrival{1670,0,2634};
inline constexpr V3 visitorApproach{2340,0,2196};
inline constexpr std::array perimeterAlignment{
    V3{1090,0,2440},V3{1058,0,2720},V3{1054,0,3130},V3{1057,0,3580},
    V3{1130,0,3712},V3{1720,0,3720},V3{2370,0,3710},V3{3050,0,3725},
    V3{3610,0,3715},V3{3725,0,3615},V3{3720,0,3100},V3{3730,0,2560},
    V3{3705,0,2260},V3{3590,0,2185},V3{2990,0,2189},V3{2560,0,2196},V3{2340,0,2196}
};
inline constexpr float southGateX=2340.f;
inline constexpr V3 parkwayStart{1260.f,0.f,2188.f};
inline constexpr V3 parkwayCurveEnd{1455.f,0.f,2422.f};
inline constexpr V3 parkwayEnd=toWorld(visitorApproach);
bool reservesParkway(V3 point,float margin);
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
enum class Business { Hotel, Motel, Rental, Shops };
struct BusinessSite {
    Rectangle building;
    std::string_view name;
    Business use;
    unsigned floors;
    constexpr bool hasDriveThrough() const { return use==Business::Hotel || use==Business::Motel; }
};
inline constexpr std::array businesses{
    BusinessSite{{1454,2314,1558,2363},"GLASSPORT TERMINAL HOTEL",Business::Hotel,8},
    BusinessSite{{1615,2335,1700,2367},"RUNWAY MOTOR LODGE",Business::Motel,2},
    BusinessSite{{1971,2326,2081,2358},"HARBOR CAR RENTAL",Business::Rental,1},
    BusinessSite{{2110,2331,2263,2363},"TERMINAL MARKET WALK",Business::Shops,2},
    BusinessSite{{2900,2329,2992,2364},"THE AIRPORT TERRACE",Business::Hotel,6}
};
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
    Runway{{1260,3038,3520,3086},"12R","30L"},
    Runway{{1260,3441,3520,3489},"12L","30R"}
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
std::array<Barrier,entryBarrierCount> localEntryBarriers();
inline V3 boomHalfExtent(const Barrier& barrier) { return {.093f,.088f,barrier.length*.5f}; }

enum class LampType { Edge, Threshold, RunwayEnd, Taxi, Approach };
struct Lamp {
    V3 position;
    LampType type;
    unsigned sequence{};
};

float lampPulse(const Lamp&,double seconds);

} // namespace relay::airport
