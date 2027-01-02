#include "city/salvage_sites.hpp"
#include "northstar.hpp"
#include <iterator>
#include <string>
#include "city_layout.hpp"
#include "city_survey.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>
#include "city/southern_ridge.hpp"
#include "city/layout_math.hpp"

namespace relay {

using namespace city_detail;

bool GarageSite::parked(V3 position) const {
    const V3 d=position-door;
    const float z=rf::dot(d,outward);
    return std::abs(rf::dot(d,right))<2.3f && z>-10.2f && z<-4.6f && std::abs(d.y)<2.0f;
}

bool GarageSite::occupies(V3 position,float margin) const {
    const V3 d=position-door;
    const float z=rf::dot(d,outward);
    const float width=z>1.f?entranceHalfWidth()+1.1f:buildingHalfWidth();
    return std::abs(rf::dot(d,right))<width+margin && z>-buildingDepth()-margin && z<apron+margin;
}

float GarageSite::pavingWeight(V3 position) const {
    const V3 d=position-door;
    const float z=rf::dot(d,outward), x=std::abs(rf::dot(d,right));
    const float bayWidth=residence()?homeGarageHalfWidth:buildingHalfWidth();
    const float bayDepth=residence()?homeGarageDepth:buildingDepth();
    if (z>=apron || z<=-bayDepth-1.0f || x>=bayWidth+1.0f) return 0.f;
    const float width=rf::mix(bayWidth,entranceHalfWidth()+.43f,smooth(z+.75f));
    return smooth((width+.72f-x)/.72f)*smooth(z+bayDepth+1.f)*smooth((apron-z)/2.35f);
}

float FuelSite::throatHalfWidth(float out) const {
    return entranceHalfWidth+.88f*smooth(out/apron);
}

namespace {
float fuelTurnRadius(unsigned pump) { return pump<2?7.22f:8.82f; }
}

float FuelSite::laneEdge(V3 position) const {
    const V3 delta=position-forecourt;
    if (std::abs(delta.x)>34.f || std::abs(delta.z)>34.f) return 100.f;
    const float x=std::abs(rf::dot(delta,right)),z=rf::dot(delta,outward);
    if (z>=0.f) return std::max(std::abs(x-entranceOffset)-throatHalfWidth(z),z-apron-.78f);
    const float width=rf::mix(laneHalfWidth,entranceHalfWidth,smooth((z+2.15f)/2.15f));
    float edge=100.f;
    for (unsigned pump:{0u,2u}) {
        const float aisle=laneZ(pump),radius=fuelTurnRadius(pump);
        const float cx=entranceOffset-radius,cz=aisle+radius;
        const float distance=x<=cx?std::abs(z-aisle):
            z>=cz?std::abs(x-entranceOffset):std::abs(std::hypot(x-cx,z-cz)-radius);
        edge=std::min(edge,distance-width);
    }
    return edge;
}

std::array<V3,11> FuelSite::lanePath(bool exit,unsigned pump) const {
    const float radius=fuelTurnRadius(pump);
    const float z=laneZ(pump);
    const float sign=exit?-1.f:1.f;
    std::array<V3,11> path;
    path.front()=mouth(exit);
    for (unsigned i=0;i<9;++i) {
        const float angle=rf::pi*.5f*float(i)/8.f;
        path[i+1]=at(sign*(entranceOffset-radius*(1.f-std::cos(angle))),z+radius*(1.f-std::sin(angle)));
    }
    path.back()=bay(pump);
    if (exit) std::reverse(path.begin(),path.end());
    return path;
}

unsigned FuelSite::closestPump(V3 position) const {
    const auto local=position-forecourt;
    return (rf::dot(local,outward)<-laneDepth?2u:0u)+(rf::dot(local,right)<0.f?1u:0u);
}

bool FuelSite::parked(V3 position,unsigned pump) const {
    const V3 center=bay(pump);
    return std::abs(position.y-center.y)<1.8f && rf::flatDistance(position,center)<=padRadius;
}

bool FuelSite::occupies(V3 position,float margin) const {
    const auto d=position-forecourt;
    if (std::abs(d.x)>38.f+margin || std::abs(d.z)>38.f+margin) return false;
    const float z=rf::dot(d,outward),x=std::abs(rf::dot(d,right));
    return z>=-depth-margin && z<=apron+margin &&
        (z<=margin?x<=halfWidth+margin:std::abs(x-entranceOffset)<=throatHalfWidth(z)+margin);
}

float FuelSite::pavingWeight(V3 position) const {
    const auto d=position-forecourt;
    if (std::abs(d.x)>38.f || std::abs(d.z)>38.f) return 0.f;
    const float z=rf::dot(d,outward), x=std::abs(rf::dot(d,right));
    const float apronWeight=smooth((throatHalfWidth(z)+.82f-std::abs(x-entranceOffset))/.82f)*
        smooth((apron+.27f-z)/.64f)*smooth(z+2.f);
    const float court=smooth((halfWidth+.82f-x)/.82f)*smooth(z+depth+.85f)*smooth((2.27f-z)/.97f);
    return std::max(court,apronWeight);
}

void CityLayout::placeFuelSites() {
    struct DistrictFuel { std::string_view name; V3 center; unsigned cents; };
    constexpr std::array<DistrictFuel,originalFuelCount> districts{{
        {"Westbank Fuel",{-875,0,265},112}, {"Foundry Fuel",{-160,0,105},116},
        {"Eastbank Fuel",{715,0,90},109}, {"Orchard Fuel",{-50,0,-950},105}
    }};
    for (unsigned index=0;index<districts.size();++index) {
        const auto& district=districts[index];
        float best=std::numeric_limits<float>::infinity();
        for (unsigned id=0;id<streets_.size();++id) {
            const auto& street=streets_[id];
            if (street.kind==StreetKind::Bridge || street.circuit!=CircuitSection::None ||
                street.length<55.f || street.curved()) continue;
            const float start=junctions_[street.junctions[0]].radius+FuelSite::halfWidth+8.f;
            const float end=street.length-junctions_[street.junctions[1]].radius-FuelSite::halfWidth-8.f;
            for (float along=start;along<=end;along+=9.f) for (float side:{-1.f,1.f}) {
                const float apron=street.vergeWidth(along,side*street.halfWidth)+1.7f;
                const V3 outward=street.lateral(along)*(-side);
                V3 court=street.at(along,side*(street.halfWidth+apron));
                court.y=streetElevation(street,along,side*(street.halfWidth-.25f))+.023f;
                const RoadPoint entry{id,along-side*FuelSite::entranceOffset}, exit{id,along+side*FuelSite::entranceOffset};
                FuelSite site{district.name,entry,exit,court,outward,rf::cross({0,1,0},outward),side,apron,district.cents};
                const float distance=rf::flatDistance(district.center,court)+(street.kind==StreetKind::Avenue?0.f:35.f);
                if (distance>=best || landUse(court)==LandUse::Civic || airport::contains(court,45.f) ||
                    airport::reservesApproach(court,47.f)) continue;
                bool clear=true;
                for (float x:{-FuelSite::halfWidth,0.f,FuelSite::halfWidth}) for (float z:{0.f,-11.f,-FuelSite::depth}) {
                    const V3 p=site.at(x,z);
                    clear&=sidewalkClearance(p)>.75f && waterDistance(p.x,p.z)>19.f &&
                        !occupiesGarage(p,4.f) && std::abs(landElevation(p.x,p.z)-court.y)<1.8f;
                }
                for (unsigned earlier=0;earlier<index;++earlier)
                    clear&=rf::flatDistance(court,fuelSites_[earlier].forecourt)>85.f;
                if (clear) {
                    best=distance;
                    fuelSites_[index]=site;
                }
            }
        }
        if (!fuelSites_[index].name.empty()) indexFuel(index);
    }
}

void CityLayout::placeRegionalServices(bool outer) {
    struct Frontage {
        RoadPoint road;
        V3 door, outward, right;
        float side, apron;
    };
    const auto placement=[&](V3 target,float width,float depth,float setback,float lip,float drivewaySeparation=0.f,
                             bool countryside=false)
        -> std::optional<Frontage> {
        float best=std::numeric_limits<float>::infinity();
        std::optional<Frontage> result;
        for (unsigned id=0;id<streets_.size();++id) {
            const auto& road=streets_[id];
            if (road.rampDirection || road.kind==StreetKind::Bridge || road.circuit!=CircuitSection::None) continue;
            if (countryside && (!road.outskirts || road.lanesPerDirection()!=1u || road.airportAccess || road.travelDirection())) continue;
            const float reserve=width+8.f;
            const float start=junctions_[road.junctions[0]].radius+reserve;
            const float end=road.length-junctions_[road.junctions[1]].radius-reserve;
            for (float along=start;along<=end;along+=8.f) {
                const auto forward=road.heading(along,true);
                if (rf::dot(forward,road.heading(along-width,true))<.9997f ||
                    rf::dot(forward,road.heading(along+width,true))<.9997f) continue;
                for (const float side:{-1.f,1.f}) {
                    const float apron=road.sidewalk+setback;
                    const auto outward=road.lateral(along)*(-side);
                    const auto right=rf::cross({0,1,0},outward);
                    auto door=road.at(along,side*(road.halfWidth+apron));
                    const float score=rf::flatDistance(target,door)+(road.kind==StreetKind::Orchard?18.f:0.f);
                    if (score>=best || door.x*target.x<=0.f || door.z*target.z<=0.f ||
                        insideBeltway(door)==countryside) continue;
                    if (std::ranges::any_of(garages_,[&](const GarageSite& other) {
                            return rf::flatDistance(other.door,door)<115.f;
                        }) || std::ranges::any_of(fuelSites_,[&](const FuelSite& other) {
                            return !other.name.empty() && rf::flatDistance(other.forecourt,door)<135.f;
                        })) continue;
                    const auto center=door+outward*((apron-depth)*.5f);
                    if (highway_.reserves(center,std::hypot(width,(depth+apron)*.5f)+4.f)) continue;
                    const float edge=side*(road.halfWidth-.25f);
                    door.y=streetElevation(road,along,edge)+lip;
                    // Both fuel lanes feed the same flat forecourt. Use frontages with a gentle
                    // grade across the two mouths so neither driveway becomes a steep ramp.
                    if (std::abs(streetElevation(road,along-drivewaySeparation,edge)-door.y)>.25f ||
                        std::abs(streetElevation(road,along+drivewaySeparation,edge)-door.y)>.25f) continue;
                    const auto samplesX=unsigned(std::ceil(width/3.f)),samplesZ=unsigned(std::ceil(depth/6.f));
                    const float gradeTolerance=countryside?.70f:1.8f;
                    bool clear=true;
                    for (unsigned x=0;x<=samplesX && clear;++x) for (unsigned z=0;z<=samplesZ;++z) {
                        const auto point=door+right*rf::mix(-width,width,float(x)/float(samplesX))-
                            outward*(depth*float(z)/float(samplesZ));
                        if (cellIndex(point.x,point.z)<0 || sidewalkClearance(point)<.65f || airport::contains(point) ||
                            airport::reservesApproach(point,15.f) ||
                            waterDistance(point.x,point.z)<14.f || std::abs(landElevation(point.x,point.z)-door.y)>gradeTolerance ||
                            (countryside && landUse(point)!=LandUse::Meadow) ||
                            (outer && (southern::inHills(point.x,point.z) || occupiesService(point,6.f) ||
                                insideBeltway(point) || northstar::reserved(point)))) {
                            clear=false;
                            break;
                        }
                    }
                    if (!clear) continue;
                    best=score;
                    result=Frontage{{id,along},door,outward,right,side,apron};
                }
            }
        }
        return result;
    };
    struct Workshop {
        std::string_view name;
        V3 target;
        Facility type;
        WorkshopBranch branch;
    };
    if (!outer) {
        const auto home=placement({-2700.f,0.f,1080.f},GarageSite::homeLotHalfWidth+.5f,GarageSite::homeLotDepth+.5f,
            3.8f,.065f,0.f,true);
        if (!home) throw std::logic_error("Missing safehouse frontage");
        garages_.push_back({home->road,home->door,home->outward,home->right,home->side,home->apron,Facility::Safehouse});
        indexGarage(unsigned(garages_.size()-1u));
    }
    constexpr Workshop workshops[]{
        {"Beacon Hill Performance",{-2550,0,1800},Facility::Tuning,WorkshopBranch::BeaconHill},
        {"Slate End Bodyworks",{-2900,0,2500},Facility::BodyWorks,WorkshopBranch::SlateEnd},
        {"Moorland Auto Repair",{-2950,0,480},Facility::Repair,WorkshopBranch::Moorland},
        {"Highridge Performance",{1550,0,2350},Facility::Tuning,WorkshopBranch::Highridge},
        {"Northwood Bodyworks",{540,0,3050},Facility::BodyWorks,WorkshopBranch::Northwood},
        {"Hollow End Auto Repair",{2950,0,1670},Facility::Repair,WorkshopBranch::HollowEnd},
        {"Glasshouse Performance",{2950,0,-580},Facility::Tuning,WorkshopBranch::Glasshouse},
        {"East Mill Bodyworks",{2240,0,-2360},Facility::BodyWorks,WorkshopBranch::EastMill},
        {"Granary Auto Repair",{680,0,-2960},Facility::Repair,WorkshopBranch::Granary},
        {"Vine Farm Performance",{-650,0,-2460},Facility::Tuning,WorkshopBranch::VineFarm},
        {"Fen Cross Bodyworks",{-2450,0,-1915},Facility::BodyWorks,WorkshopBranch::FenCross},
        {"West Marsh Auto Repair",{-3000,0,-730},Facility::Repair,WorkshopBranch::WestMarsh},
    };
    constexpr Workshop outerWorkshops[]{
        {"Cedar Pass Performance",{-3100,0,-1400},Facility::Tuning,WorkshopBranch::CedarPass},
        {"Summit Motor Works",{-1240,0,-2930},Facility::Tuning,WorkshopBranch::Summit},
        {"Orchard Grove Tuning",{3160,0,-1880},Facility::Tuning,WorkshopBranch::OrchardGrove},
        {"North Shore Performance",{970,0,3230},Facility::Tuning,WorkshopBranch::NorthShore},
    };
    for (const auto& workshop:outer?std::span<const Workshop>(outerWorkshops):std::span<const Workshop>(workshops)) {
        const auto frontage=placement(workshop.target,GarageSite::halfWidth+.5f,GarageSite::depth+.5f,3.8f,.092f,0.f,outer);
        if (!frontage) throw std::logic_error(std::string("Missing regional workshop frontage for ")+std::string(workshop.name));
        const auto& site=*frontage;
        garages_.push_back({site.road,site.door,site.outward,site.right,site.side,site.apron,workshop.type,workshop.name,
            workshop.branch});
        indexGarage(unsigned(garages_.size()-1u));
    }
    struct FuelStop {
        std::string_view name;
        V3 target;
        unsigned price;
    };
    constexpr FuelStop stops[]{
        {"Beacon Ridge Fuel",{-2245,0,2200},108},
        {"North Orchard Fuel",{-430,0,2800},103},
        {"Highridge Fuel",{930,0,2770},111},
        {"East Fields Fuel",{2750,0,580},105},
        {"Old Stone Fuel",{2930,0,-1280},106},
        {"South Mill Fuel",{340,0,-2860},101},
        {"South Pasture Fuel",{-1210,0,-2620},103},
        {"Moor Gate Fuel",{-3130,0,-485},104},
    };
    constexpr FuelStop outerStops[]{
        {"Bracken Fuel",{-2240,0,-1820},105},
        {"Cedar Creek Fuel",{-3370,0,-1320},107},
        {"Orchard Grove Fuel",{2640,0,-2690},103},
        {"North Shore Fuel",{1210,0,3540},109},
        {"Foxfield Fuel",{3350,0,1220},104},
    };
    for (const auto& stop:outer?std::span<const FuelStop>(outerStops):std::span<const FuelStop>(stops)) {
        const auto frontage=placement(stop.target,FuelSite::halfWidth+.55f,FuelSite::depth+.7f,2.4f,.023f,
            FuelSite::entranceOffset,outer);
        if (!frontage) throw std::logic_error(std::string("Missing regional fuel frontage for ")+std::string(stop.name));
        const auto& site=*frontage;
        const auto [street,along]=site.road;
        const float spacing=site.side*FuelSite::entranceOffset;
        fuelSites_.push_back({stop.name,{street,along-spacing},{street,along+spacing},
            site.door,site.outward,site.right,site.side,site.apron,stop.price});
        indexFuel(unsigned(fuelSites_.size()-1u));
    }
}

void CityLayout::placeOuterFuelStops() {
    struct Site { std::string_view name; V3 near; unsigned price; bool airport; bool opposite{}; };
    constexpr std::string_view airportFuel="Airport Parkway Fuel";
    const auto parkway=rf::mix(airport::parkwayCurveEnd,airport::parkwayEnd,.615f);
    const std::array requests{
        Site{airportFuel,parkway,112u,true},
        Site{"West Heath Fuel",{-3560.f,0.f,1100.f},107u,false},
        Site{"South Downs Fuel",{-730.f,0.f,-3190.f},102u,false},
        Site{"East Boundary Fuel",{3240.f,0.f,-1570.f},106u,false},
        Site{"North Link Fuel",{570.f,0.f,3130.f},109u,false},
        Site{"Airport Parkway Return Fuel",parkway,112u,true,true}
    };
    for (const auto& request:requests) {
        float oppositeSide=0.f;
        if (request.opposite) {
            const auto first=std::ranges::find(fuelSites_,airportFuel,&FuelSite::name);
            if (first==fuelSites_.end()) continue;
            oppositeSide=-first->streetSide;
        }
        std::optional<FuelSite> selected;
        float score=std::numeric_limits<float>::max();
        for (unsigned index=0;index<streets_.size();++index) {
            const auto& road=streets_[index];
            if (!road.outskirts || road.travelDirection() || road.kind==StreetKind::Bridge ||
                road.access!=CityStreet::AirportAccess::Public || road.circuit!=CircuitSection::None ||
                (request.airport && !road.airportExpress)) continue;
            const float reserve=FuelSite::halfWidth+8.f;
            const float start=junctions_[road.junctions[0]].radius+reserve;
            const float end=road.length-junctions_[road.junctions[1]].radius-reserve;
            if (start>end) continue;
            const float projected=std::clamp(road.project(request.near).along,start,end);
            for (float move:{0.f,14.f,-14.f,29.f,-29.f,54.f,-54.f}) for (float side:{-1.f,1.f}) {
                if (request.opposite && side!=oppositeSide) continue;
                const float along=projected+move;
                if (along<start || along>end || insideBeltway(road.at(along))) continue;
                const float apron=road.vergeWidth(along,side*road.halfWidth)+(road.airportExpress?6.f:3.3f);
                const auto out=road.lateral(along)*-side;
                auto court=road.at(along,side*(road.halfWidth+apron));
                const float gap=rf::flatDistance(court,request.near);
                if (gap>=score || (request.airport && gap>345.f) || airport::contains(court,28.f) ||
                    std::ranges::any_of(fuelSites_,[&](const FuelSite& site) {
                        if (request.opposite && site.name==airportFuel) return false;
                        return rf::flatDistance(court,site.forecourt)<125.f;
                    })) continue;
                court.y=streetElevation(road,along,side*(road.halfWidth-.25f))+.023f;
                const float split=side*FuelSite::entranceOffset;
                const float edge=side*(road.halfWidth-.25f);
                const float driveRise=request.airport?.38f:.19f;
                if (std::abs(streetElevation(road,along-split,edge)-court.y)>driveRise ||
                    std::abs(streetElevation(road,along+split,edge)-court.y)>driveRise) continue;
                const FuelSite site{request.name,{index,along-split},{index,along+split},court,out,
                    rf::cross(V3{0.f,1.f,0.f},out),side,apron,request.price};
                bool clear=true;
                const float maximumRelief=request.opposite?2.12f:1.9f;
                for (float x:{-FuelSite::halfWidth,0.f,FuelSite::halfWidth})
                    for (float z:{0.f,-FuelSite::depth*.5f,-FuelSite::depth}) {
                        const auto point=site.at(x,z);
                        clear&=cellIndex(point.x,point.z)>=0 && sidewalkClearance(point)>.61f &&
                            waterDistance(point.x,point.z)>16.f && !airport::contains(point,1.f) &&
                            !highway_.reserves(point,3.f) && !occupiesGarage(point,3.f) &&
                            std::abs(landElevation(point.x,point.z)-court.y)<maximumRelief;
                    }
                if (clear) {
                    score=gap;
                    selected=site;
                }
            }
        }
        if (selected) {
            fuelSites_.push_back(*selected);
            indexFuel(unsigned(fuelSites_.size()-1u));
        }
    }
}

bool CityLayout::occupiesGarage(V3 position,float margin) const {
    return std::any_of(garages_.begin(),garages_.end(),[&](const GarageSite& site) {
        return site.occupies(position,margin);
    });
}

const GarageSite& CityLayout::nearestRepair(V3 position) const {
    const GarageSite* nearest=&repairShop();
    float distance=rf::flatDistance(nearest->door,position);
    for (const auto& site:garages_) {
        if (site.kind!=Facility::Repair) continue;
        const float gap=rf::flatDistance(site.door,position);
        if (gap>=distance) continue;
        distance=gap;
        nearest=&site;
    }
    return *nearest;
}

const GarageSite* CityLayout::parkedGarage(V3 position) const {
    if (const auto* cell=serviceCell(position)) for (const unsigned id:cell->garages)
        if (garages_[id].parked(position)) return &garages_[id];
    return nullptr;
}

const FuelSite* CityLayout::nearbyFuel(V3 position) const {
    if (const auto* cell=serviceCell(position)) for (const unsigned id:cell->fuel) {
        const auto& site=fuelSites_[id];
        if (std::abs(position.y-site.forecourt.y)<2.2f && site.occupies(position,.3f)) return &site;
    }
    return nullptr;
}

bool CityLayout::occupiesService(V3 position,float margin) const {
    if (salvage_sites::reserved(position,margin+1.f)) return true;
    if (northstar::reserved(position,margin) || airport::contains(position,margin) || airport::reservesParkway(position,margin)) return true;
    if (railway_.reserves(position,margin)) return true;
    if (std::ranges::any_of(destinations_,[&](const CityDestination& site) {
        return site.occupies(position,margin);
    })) return true;
    return highway_.reserves(position,margin) || occupiesGarage(position,margin) || std::any_of(fuelSites_.begin(),fuelSites_.end(),[&](const FuelSite& site) {
        return !site.name.empty() && site.occupies(position,margin);
    });
}

float CityLayout::drivewayWeight(V3 position) const {
    // The .5 driveway contour must coincide with the asphalt edge. A wider
    // apron would give tyres a strip of concrete across the through lane.
    float weight=std::max(airport::parkingDriveWeight(position),rf::clamp(.5f-northstar::parkingEdge(position)));
    if (const auto* cell=serviceCell(position)) {
        for (const unsigned id:cell->garages) weight=std::max(weight,garages_[id].pavingWeight(position));
        for (const unsigned id:cell->fuel) weight=std::max(weight,fuelSites_[id].pavingWeight(position));
        for (const unsigned id:cell->destinations) weight=std::max(weight,destinations_[id].pavingWeight(position));
    }
    return weight;
}

float CityLayout::sidewalkClearance(V3 position) const {
    return locate(position.x,position.z,true).edge;
}
float CityLayout::fuelLaneEdge(V3 p) const {
    float edge=100.f;
    if (const auto* cell=serviceCell(p)) for (const unsigned id:cell->fuel)
        edge=std::min(edge,fuelSites_[id].laneEdge(p));
    return edge;
}

} // namespace relay
