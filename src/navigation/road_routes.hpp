#pragma once

#include "city_layout.hpp"

namespace relay::route_detail {

enum class RouteSurface { Street, Mainline, Ramp };
struct RoadLeg {
    unsigned section;
    float start,end,side{};
    RouteSurface surface=RouteSurface::Street;
};

using CarriagewayPoint=MotorwayPoint;
struct RouteEndpoint { RoadPoint road; int direction{}; std::optional<MotorwayPoint> motorway{}; };
float distanceAhead(const HighwaySection&,CarriagewayPoint from,CarriagewayPoint to);

std::vector<RoadLeg> shortestRoute(const CityLayout&,RoadPoint from,RoadPoint to,
                                   const std::optional<HighwayContact>& deck);
std::vector<RoadLeg> fastestRoute(const CityLayout&,RouteEndpoint from,RouteEndpoint to,
                                  const std::optional<HighwayContact>& deck);
std::vector<float> fastestRouteDistances(const CityLayout&,RouteEndpoint from,std::span<const RouteEndpoint> destinations,
                                         const std::optional<HighwayContact>& deck);

} // namespace relay::route_detail
