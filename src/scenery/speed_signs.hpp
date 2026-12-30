#pragma once

#include "city_layout.hpp"
#include "highway_guidance.hpp"
#include "road_rules.hpp"

namespace relay::scenery {

// Keep the traffic rules independent of furniture availability. A placement
// callback may reject a site (e.g. a driveway or a gantry) and request a retry.
template<class Place>
void streetSpeedSigns(const CityLayout& city,Place place) {
    struct Posted { V3 position,normal; unsigned limit; };
    std::vector<Posted> posted;
    const auto& roads=city.streets();
    for (const auto& road:roads) {
        if (road.rampDirection || road.circleRadius>0.f || road.tunnel || road.kind==StreetKind::Drag ||
            road.kind==StreetKind::Bridge || road.circuit!=CircuitSection::None ||
            road.access==CityStreet::AirportAccess::Closed) continue;
        for (const bool forward:{true,false}) {
            if (road.travelDirection() && forward!=(road.travelDirection()>0)) continue;
            const auto& origin=city.junctions()[road.junctions[forward?0u:1u]];
            const auto& end=city.junctions()[road.junctions[forward?1u:0u]];
            const float first=origin.radius+2.f,last=road.length-end.radius-5.f;
            if (first+8.f>last) continue;
            const auto station=[&](float d){ return forward?d:road.length-d; };
            const auto limit=[&](float d) { return streetSpeedLimitKph(city,road.at(station(d))); };
            const unsigned startLimit=limit(first);
            bool newZone=false,majorJunction=false;
            for (auto id:origin.streets) {
                const auto& incoming=roads[id];
                const bool toward=incoming.junctions[1]==road.junctions[forward?0u:1u];
                if (&incoming==&road || (incoming.travelDirection() &&
                    toward!=(incoming.travelDirection()>0))) continue;
                majorJunction|=incoming.lanesPerDirection()>1 && incoming.name!=road.name;
                const float along=std::min(incoming.length*.5f,origin.radius+4.f);
                if (incoming.rampDirection ||
                    streetSpeedLimitKph(city,incoming.at(toward?incoming.length-along:along))!=startLimit) {
                    newZone=true;
                    break;
                }
            }
            // Sample in the direction of travel. Refine the change to within
            // half a metre, then keep every retry inside the new speed zone.
            const auto post=[&](float from,unsigned kph,bool change) {
                const float keep=change?(kph<=15u?5.f:13.f):39.f;
                const float signSide=forward?1.f:-1.f;
                for (float delay:{0.f,2.f,5.f,9.f,14.f,20.f,27.f}) {
                    const float d=from+delay;
                    if (d+keep>last || limit(d)!=kph || limit(d+keep)!=kph) break;
                    const float along=station(d);
                    if (streetSpeedLimitKph(city,road.at(along,road.laneCenter(forward,0)))!=kph) continue;
                    const auto normal=road.heading(along,forward)*-1.f;
                    const float width=road.vergeWidth(along,signSide);
                    if (!road.dividedParkway() && width<1.02f) continue;
                    const float offset=road.dividedParkway()?1.65f:std::min(1.72f,width-.14f);
                    auto foot=road.at(along,signSide*(road.halfWidth+offset));
                    const float spacing=change?40.f:kph>=80?315.f:235.f;
                    if (std::ranges::any_of(posted,[&](const Posted& other) {
                        if (other.limit!=kph || rf::dot(normal,other.normal)<.86f) return false;
                        const float lateral=rf::dot(foot-other.position,road.lateral(along));
                        return std::abs(lateral)<15.f && rf::flatDistance(foot,other.position)<spacing;
                    })) return;
                    const auto paving=city.paving(foot.x,foot.z);
                    if (paving.driveway || paving.circuit || paving.road<CityStreet::curbRampWidth+.11f ||
                        (!road.dividedParkway() && paving.verge>-.10f)) continue;
                    foot.y=paving.elevation;
                    if (!place(road,along,foot,normal,kph)) continue;
                    posted.push_back({foot,normal,kph});
                    return;
                }
            };
            if (newZone) post(first+4.f,startLimit,true);
            else if ((road.lanesPerDirection()>1 && majorJunction) ||
                road.length>395.f || (road.kind==StreetKind::Orchard && road.length>310.f))
                post(first+15.f,startLimit,false);

            unsigned previous=startLimit;
            for (float d=first+8.f;d<=last;d+=8.f) {
                const auto next=limit(d);
                if (next==previous) continue;
                float lo=d-8.f,hi=d;
                for (int j=0;j<4;++j) {
                    const float middle=(lo+hi)*.5f;
                    if (limit(middle)==previous) lo=middle;
                    else hi=middle;
                }
                post(std::max(first+3.f,hi+.5f),next,true);
                previous=next;
            }
        }
    }
}

template<class Place>
void motorwaySpeedSigns(const Highway& highway,Place place) {
    const auto& sections=highway.sections();
    for (unsigned index=0;index<sections.size();++index) {
        const auto& road=sections[index];
        if (!road.mainline() && !road.regionalLink()) continue;
        for (float side:{-1.f,1.f}) {
            // Regional links and the two M45 bores are separate one-way roads.
            if (!road.mainline() && side>0.f) continue;
            std::vector<float> posted;
            const float travel=Highway::travelSign(side);
            const auto request=[&](float start,float spacing) {
                for (float advance=0.f;advance<=180.f;advance+=6.f) {
                    const float distance=start+travel*advance;
                    if (!road.ring() && (distance<70.f || distance>road.length()-70.f)) continue;
                    const float s=road.station(distance);
                    // A sign before the merge cannot inform entering drivers.
                    // Retry downstream of its exclusion radius instead.
                    bool tooClose=false;
                    for (float old:posted) {
                        const float delta=(old-s)*travel;
                        const float ahead=road.ring()?std::remainder(delta,road.length()):delta;
                        if (std::abs(ahead)>=spacing) continue;
                        if (ahead+advance>=0.f) return;
                        tooClose=true;
                    }
                    if (tooClose) continue;
                    if (atMotorwayEntry(highway,index,s,side)) continue;
                    if (road.stadiumBranch() && (s<road.portalStart+25.f || s>road.portalEnd-55.f)) continue;
                    if (!place(index,s,side,motorwaySpeedLimitKph(road))) continue;
                    posted.push_back(s);
                    return;
                }
            };
            // Confirm the host road's limit after each merge, never on a slip
            // lane or directly in the gore. Fill long gaps with repeaters.
            for (const auto& ramp:sections)
                if (ramp.entrance && ramp.mergeHighway==index && ramp.mergeSide==side)
                    request(ramp.mergeDistance+travel*82.f,190.f);
            const float begin=road.stadiumBranch()?road.portalStart+92.f:144.f;
            const float end=road.stadiumBranch()?road.portalEnd-70.f:road.length()-70.f;
            for (float d=begin;d<end;d+=680.f)
                request(side<0.f?d:road.length()-d,370.f);
        }
    }
}
}
