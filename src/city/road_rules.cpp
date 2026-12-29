#include "road_rules.hpp"
#include "city_layout.hpp"
#include "northstar.hpp"

namespace relay {
unsigned streetSpeedLimitKph(const CityLayout& city,V3 position) {
    constexpr airport::Rectangle checkpoint{1065,airport::controlRoadZ-12.f,1220,airport::controlRoadZ+12.f};
    constexpr airport::Rectangle southCheckpoint{airport::southGateX-7.5f,airport::southGateZ-16.f,
        airport::southGateX+7.5f,airport::southGateZ+15.f};
    const auto local=airport::toLocal(position);
    if ((checkpoint.contains(local) && local.x>=airport::westGateX-30.f) || southCheckpoint.contains(local)) return 15u;
    if (airport::reservesParkway(position,-5.f) ||
        (((position.x>1460.f && position.z>1840.f) ||
          northstar::district(position,15.f)) && city.roadClearance(position)<.8f)) {
        const auto nearest=city.nearestRoad(position);
        if (const auto& road=city.streets()[nearest.street]; road.airportExpress &&
            std::abs(road.project(position).offset)<road.halfWidth+.80f) {
            return city.junctions()[road.junctions[0]].motorwayFork && nearest.along<130.f?55u:90u;
        }
        const auto name=city.streets()[nearest.street].name;
        if (name==northstar::gateName) return 35u;
        if (name==northstar::loop || name==northstar::parkway) return 40u;
    }
    if (airport::contains(position)) return 30u;
    return city.insideBeltway(position)?50u:80u;
}

unsigned motorwaySpeedLimitKph(const HighwaySection& road) {
    return road.ring()?120u:100u;
}

unsigned streetApproachPriority(const CityStreet& road) {
    // A broad two-way collector is still a main road even with a
    // single marked lane each way. Local access and slip roads yield.
    if (road.circleRadius>0.f) return 5u;
    if (road.rampDirection) return 0u;
    if (road.lanesPerDirection()>1u) return 1u+road.lanesPerDirection();
    return road.halfWidth>=6.1f || road.tunnel?2u:1u;
}
}
