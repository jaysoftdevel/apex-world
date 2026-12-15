#include "road_rules.hpp"
#include "city_layout.hpp"

namespace relay {
unsigned streetSpeedLimitKph(const CityLayout& city,V3 position) {
    constexpr airport::Rectangle checkpoint{1065,airport::controlRoadZ-12.f,1220,airport::controlRoadZ+12.f};
    constexpr airport::Rectangle southCheckpoint{airport::southGateX-12.f,2228.f,airport::southGateX+12.f,2326.f};
    constexpr airport::Rectangle express{1302.f,2171.f,2298.f,2229.f};
    if (checkpoint.contains(position) || southCheckpoint.contains(position)) return 15u;
    if (express.contains(position)) return 90u;
    if (airport::boundary.contains(position)) return 30u;
    return city.insideBeltway(position)?50u:80u;
}

unsigned motorwaySpeedLimitKph(const HighwaySection& road) {
    return road.ring()?120u:100u;
}
}
