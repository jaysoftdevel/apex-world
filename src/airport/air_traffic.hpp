#pragma once

#include "../airport.hpp"

#include <span>

namespace relay::airport {

inline constexpr float standZ=2838.f;
inline constexpr float doorX=1.96f,doorY=3.64f,doorZ=10.4f;
inline constexpr float bridgeRetracted=3.0f;
inline constexpr float dockHeight=grade+doorY+pavementLift;
struct Stand {
    Rectangle pier;
    std::string_view number;
    float aircraftX;

    constexpr V3 center() const { return {aircraftX,grade+pavementLift,standZ}; }
    constexpr V3 door() const { return {aircraftX+doorX,dockHeight,standZ-doorZ}; }
    constexpr V3 bridgeHinge() const { return {aircraftX+doorX+8.95f,dockHeight,standZ-doorZ}; }
};

inline constexpr std::array stands{
    Stand{{1600,2718,1622,2782},"A1",1603}, Stand{{1676,2718,1698,2787},"A2",1679},
    Stand{{1752,2718,1774,2792},"A3",1755}, Stand{{2133,2718,2155,2792},"B1",2136},
    Stand{{2198,2718,2220,2787},"B2",2201}, Stand{{2263,2718,2285,2782},"B3",2266}
};

enum class FlightPhase { Approach, LandingRoll, TaxiIn, Docked, Pushback, TaxiOut, TakeoffRoll, Departure };

struct Aircraft {
    V3 position,heading;
    float pitch{},bank{},gear=1.f,speed{};
    std::array<char,7> number{};
    std::uint64_t id{};
    unsigned livery{},stand{},runway{};
    FlightPhase phase=FlightPhase::Docked;
    bool airborne() const { return phase==FlightPhase::Approach || phase==FlightPhase::Departure; }
    std::string_view callsign() const { return {number.data(),6u}; }
};

struct AirTrafficFrame {
    std::array<Aircraft,stands.size()*2u> aircraft{};
    std::array<float,stands.size()> jetways{};
    unsigned count{};
    std::span<const Aircraft> planes() const { return std::span(aircraft).first(count); }
};

// The same timetable drives the scene, the radar, and the gate couplings.
AirTrafficFrame airTraffic(double seconds,unsigned seed=0x5ca7u);

} // namespace relay::airport
