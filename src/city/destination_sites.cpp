#include "city/southern_ridge.hpp"
#include "northstar.hpp"
#include "spatial_index.hpp"

#include <limits>
#include <stdexcept>
#include <string>

namespace relay {
namespace {

float smooth(float value) {
    const float t=rf::clamp(value);
    return t*t*(3.f-2.f*t);
}

float courtEdge(const CityDestination& site,V3 p) {
    const auto relative=p-site.front;
    const float z=rf::dot(relative,site.outward);
    return std::max({std::abs(rf::dot(relative,site.right))-site.halfWidth,z,-site.depth-z});
}

}

bool CityDestination::occupies(V3 p,float margin) const {
    return courtEdge(*this,p)<=margin || laneEdge(p)<=margin;
}

float CityDestination::laneEdge(V3 p) const {
    if (!commercial()) return 100.f;
    const V3 d=p-front;
    const float x=std::abs(rf::dot(d,right)),z=rf::dot(d,outward);
    const float width=(kind==DestinationKind::Hotel?3.55f:4.15f)+1.15f*smooth(z/apron);
    const float throat=std::max({std::abs(x-throatOffset())-width,z-apron-.06f,-z-4.f});
    if (kind!=DestinationKind::Hotel) return throat;
    // Both curb cuts join the one-way drop-off in front of the porte cochere.
    const float bend=std::max({x-20.55f,z+.75f,-z-14.f});
    return std::min(throat,bend);
}

float CityDestination::pavingWeight(V3 p) const {
    const float edge=std::min(courtEdge(*this,p),laneEdge(p));
    return smooth((.75f-edge)/1.50f);
}

float CityDestination::gradingWeight(V3 p) const {
    const float z=rf::dot(p-front,outward);
    const float court=smooth(1.f-courtEdge(*this,p)/3.2f)*smooth(1.f-z/(commercial()?apron:.85f));
    const float driveway=smooth((.85f-laneEdge(p))/1.55f)*smooth(1.f-z/apron);
    return std::max(court,driveway);
}

void CityLayout::placeDestinations(bool retail) {
    struct Plan {
        std::string_view name;
        DestinationKind kind;
        V3 target;
        float halfWidth,depth,setback,maxRelief;
        unsigned design;
    };
    constexpr std::array plans{
        Plan{"Meridian Galleria",DestinationKind::Mall,{780,0,1240},57.f,67.f,2.1f,3.8f,0},
        Plan{"Harbour Exchange",DestinationKind::Mall,{-1160,0,-580},57.f,67.f,2.1f,3.8f,1},
        Plan{"The Regent Hotel",DestinationKind::Hotel,{550,0,380},29.f,46.f,2.8f,3.2f,0},
        Plan{"Riverside Grand Hotel",DestinationKind::Hotel,{-640,0,315},29.f,46.f,2.8f,3.2f,1},
        Plan{"Mariners' Memorial Arch",DestinationKind::MemorialArch,{-965,0,170},13.8f,22.f,1.9f,2.5f,0},
        Plan{"Founders' Column",DestinationKind::FoundersColumn,{116,0,532},12.f,23.f,1.9f,2.5f,0},
        Plan{"Eastbank Beacon Tower",DestinationKind::BeaconTower,{1020,0,335},13.f,23.f,1.9f,2.7f,0},
        Plan{"Treaty Garden Pavilion",DestinationKind::TreatyPavilion,{-240,0,-840},13.f,25.f,1.9f,2.7f,0},
        Plan{"Northwood Observatory",DestinationKind::Observatory,{-620,0,2900},13.8f,25.f,2.10f,4.0f,0},
        Plan{"Easthope Windmill",DestinationKind::Windmill,{685,0,-2650},12.4f,25.f,1.9f,4.0f,0},
        Plan{"Moor Gate Viaduct",DestinationKind::RailViaduct,{-2775,0,-1450},17.2f,25.f,2.2f,4.8f,0},
        Plan{"Eastmere Water Tower",DestinationKind::WaterTower,{2750,0,485},12.4f,25.f,2.1f,4.0f,0},
    };
    constexpr Plan shopping[]{
        {"Cedar Outfitters",DestinationKind::Store,{-3160,0,-1210},35.f,39.f,2.4f,2.2f,0},
        {"Foothill Supply",DestinationKind::Store,{-1360,0,-2820},35.f,39.f,2.4f,2.2f,1},
        {"Hollow End Cycles",DestinationKind::Store,{3130,0,1470},35.f,39.f,2.4f,2.2f,2},
        {"North Shore Market",DestinationKind::Supermarket,{910,0,3200},43.f,48.f,2.6f,2.6f,0},
        {"Green Valley Foods",DestinationKind::Supermarket,{2790,0,-2270},43.f,48.f,2.6f,2.6f,1},
        {"West Heath Grocer",DestinationKind::Supermarket,{-3300,0,960},43.f,48.f,2.6f,2.6f,2},
    };
    destinations_.reserve(plans.size()+std::size(shopping));
    for (const auto& plan:retail?std::span<const Plan>(shopping):std::span<const Plan>(plans)) {
        std::optional<CityDestination> best;
        float lowest=std::numeric_limits<float>::max();
        const float span=plan.halfWidth+6.f;
        for (unsigned id=0;id<streets_.size();++id) {
            const auto& road=streets_[id];
            if (road.rampDirection || road.kind==StreetKind::Bridge || road.kind==StreetKind::Drag ||
                road.circuit!=CircuitSection::None || road.airportAccess) continue;
            const float first=junctions_[road.junctions[0]].radius+span;
            const float last=road.length-junctions_[road.junctions[1]].radius-span;
            for (float station=first;station<=last;station+=7.f) {
                const V3 forward=road.heading(station,true);
                if (rf::dot(forward,road.heading(station-span,true))<.9994f ||
                    rf::dot(forward,road.heading(station+span,true))<.9994f) continue;
                for (const float side:{-1.f,1.f}) {
                    const float apron=road.vergeWidth(station,side)+plan.setback;
                    const V3 outward=road.lateral(station)*-side,right=rf::cross({0,1,0},outward);
                    auto front=road.at(station,side*(road.halfWidth+apron));
                    const bool outlying=retail || outerLandmark(plan.kind);
                    if (retail && (!road.outskirts || road.travelDirection() || road.dividedParkway())) continue;
                    if (outlying && insideBeltway(front)) continue;
                    const float distance=rf::flatDistance(front,plan.target)+
                        (road.kind==StreetKind::Avenue?0.f:20.f)+(!outlying && !insideBeltway(front)?250.f:0.f);
                    if (distance>=lowest || airport::contains(front,64.f) ||
                        airport::reservesApproach(front,72.f) || landUse(front)==LandUse::Civic || landUse(front)==LandUse::Orchard ||
                        std::ranges::any_of(destinations_,[&](const auto& site) {
                            return rf::flatDistance(site.front,front)<118.f;
                        })) continue;
                    front.y=streetElevation(road,station,side*road.halfWidth)+.025f;
                    CityDestination site{plan.name,plan.kind,{id,station},front,outward,right,plan.halfWidth,
                        plan.depth,apron,side,plan.design};
                    if (site.commercial()) {
                        site.approach.along+=rf::dot(right,forward)*site.throatOffset();
                        if (std::abs(streetElevation(road,site.approach.along,side*road.halfWidth)-front.y)>.48f ||
                            std::abs(streetElevation(road,2.f*station-site.approach.along,side*road.halfWidth)-front.y)>.48f)
                            continue;
                    }
                    bool clear=true;
                    for (float z=1.f;clear && z>=-site.depth-3.f;z-=5.25f) {
                        for (float x=-site.halfWidth-2.8f;x<=site.halfWidth+5.25f;x+=5.25f) {
                            const auto p=site.at(std::min(x,site.halfWidth+2.8f),z);
                            if (cellIndex(p.x,p.z)<0 || sidewalkClearance(p)<.12f || waterDistance(p.x,p.z)<10.f ||
                                landUse(p)==LandUse::Civic || landUse(p)==LandUse::Orchard || occupiesService(p,3.2f) ||
                                (retail && (southern::inHills(p.x,p.z) || northstar::reserved(p))) ||
                                (outlying && (insideBeltway(p) || highway_.reserves(p,6.f))) ||
                                std::abs(landElevation(p.x,p.z)-front.y)>plan.maxRelief) {
                                clear=false;
                                break;
                            }
                        }
                    }
                    if (!clear) continue;
                    lowest=distance;
                    best=site;
                }
            }
        }
        if (!best) throw std::logic_error(std::string("No clear street frontage for ")+std::string(plan.name));
        const unsigned id=unsigned(destinations_.size());
        destinations_.push_back(*best);
        const auto center=best->at(0.f,(best->apron-best->depth)*.5f);
        index(center,center,std::hypot(best->halfWidth,(best->depth+best->apron)*.5f)+4.f,
            [&](Cell& cell) { cell.destinations.push_back(id); });
    }
}

float CityLayout::destinationLaneEdge(V3 p) const {
    const auto* cell=serviceCell(p);
    float edge=100.f;
    if (cell) for (const unsigned id:cell->destinations) edge=std::min(edge,destinations_[id].laneEdge(p));
    return edge;
}

} // namespace relay
