#include "road_rules.hpp"
#include "city_layout.hpp"

namespace relay {
unsigned streetSpeedLimitKph(const CityLayout& city,V3 position) {
    constexpr airport::Rectangle checkpoint{1065,airport::controlRoadZ-12.f,1220,airport::controlRoadZ+12.f};
    constexpr airport::Rectangle southCheckpoint{airport::southGateX-12.f,2228.f,airport::southGateX+12.f,2326.f};
    const auto local=airport::toLocal(position);
    if (checkpoint.contains(local) || southCheckpoint.contains(local)) return 15u;
    if (airport::reservesParkway(position,-5.f) && rf::flatDistance(position,airport::parkwayStart)>85.f)
        return 90u;
    if (airport::contains(position)) return 30u;
    return city.insideBeltway(position)?50u:80u;
}

unsigned motorwaySpeedLimitKph(const HighwaySection& road) {
    return road.ring()?120u:100u;
}

unsigned streetApproachPriority(const CityStreet& road) {
    if (road.circleRadius>0.f) return 4u;
    return road.rampDirection?0u:road.lanesPerDirection();
}
}
