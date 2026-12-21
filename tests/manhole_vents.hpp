#pragma once

#include "city_layout.hpp"
#include "road_markings.hpp"
#include "scenery/road_surface.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace relay::scenery::test {
inline void manholeVents(const CityLayout& city,std::span<const AsphaltRepair> plan) {
    std::array<unsigned,4> outlets{};
    std::vector<bool> served(city.streets().size());
    Mesh projected;
    for (const auto& repair:plan) {
        if (!repair.manhole()) continue;
        const auto p=(repair.low+repair.high)*.5f;
        const auto id=city.nearestRoad(p).street;
        const auto& road=city.streets()[id];
        const auto [along,across]=road.project(p);
        if (road.access!=CityStreet::AirportAccess::Public || road.circleRadius>0.f ||
            road.circuitWeight(along)>.05f || city.occupiesService(p,1.f))
            throw std::runtime_error("Manhole on a restricted carriageway or driveway");
        for (bool start:{false,true}) {
            const auto& mark=approachMarkings(city,id,start);
            const float paintedTo=mark.start+((mark.stop>0.f || mark.crossing>0.f)?6.95f:0.f);
            if ((start?along:road.length-along)<paintedTo+.75f)
                throw std::runtime_error("Manhole overlaps a junction marking");
        }
        bool fits=false;
        for (unsigned lane=0;lane<road.lanesPerDirection();++lane)
            fits|=std::abs(std::abs(across)-road.laneCenter(true,lane))+.85f<road.laneWidth()*.5f;
        if (!fits) throw std::runtime_error("Manhole overlaps lane paint");
        served[id]=true;

        // The centre lies exactly on a sloped triangle seam. Deliberately
        // offset the surface from the analytic road to detect floating vents.
        const auto vertex=[&](float x,float z) {
            return gfx::Vertex{{p.x+x,5.f+.05f*x-.022f*z,p.z+z},{0,1,0},{1,1,1,1},0,0};
        };
        const std::array grade{vertex(-2,-2),vertex(-2,2),vertex(2,2),
                               vertex(2,2),vertex(2,-2),vertex(-2,-2)};
        projected.clear();
        projectAsphaltRepair(projected,grade,repair);
        const auto outlet=projectedManholeVent(projected,repair);
        if (bool(outlet)!=ventedCasting(repair.atlasTile) || projectedManholeVent({},repair))
            throw std::runtime_error("Missing drilled vent or steam through a sealed lid");
        if (!outlet) continue;
        if (rf::flatDistance(p,*outlet)>.0005f || std::abs(outlet->y-5.009f)>.00025f)
            throw std::runtime_error("Steam origin is detached from the projected casting");
        ++outlets[unsigned(p.x>=0.f)+2u*unsigned(p.z>=0.f)];
    }
    if (std::ranges::count(served,true)<1000 || std::ranges::min(outlets)<100u)
        throw std::runtime_error("Utility network no longer covers the city");
}
} // namespace relay::scenery::test
