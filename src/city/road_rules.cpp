#include "road_rules.hpp"
#include "city_layout.hpp"

namespace relay {
unsigned streetSpeedLimitKph(const CityLayout& city,V3 position) {
    return city.insideBeltway(position)?50u:80u;
}

unsigned motorwaySpeedLimitKph(const HighwaySection& road) {
    return road.ring()?120u:100u;
}
}
