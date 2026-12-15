#pragma once

#include "city_layout.hpp"

namespace relay::route_detail {

enum class RouteSurface { Street, Mainline, Ramp };
struct RoadLeg {
    unsigned section;
    float start,end,side{};
    RouteSurface surface=RouteSurface::Street;
};

struct CarriagewayPoint { unsigned section; float station,side; };
float distanceAhead(const HighwaySection&,CarriagewayPoint from,CarriagewayPoint to);

std::vector<RoadLeg> shortestRoute(const CityLayout&,RoadPoint from,RoadPoint to,
                                   const std::optional<HighwayContact>& deck);
std::vector<float> shortestDistances(const CityLayout&,RoadPoint from,std::span<const RoadPoint> destinations,
                                     const std::optional<HighwayContact>& deck);

} // namespace relay::route_detail
