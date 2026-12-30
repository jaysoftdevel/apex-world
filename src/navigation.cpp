#include "city/parkway.hpp"
#include <algorithm>
#include "navigation.hpp"
#include "navigation/road_routes.hpp"

#include <limits>
#include <queue>
#include <stdexcept>

namespace relay {
namespace {
constexpr float sampleSpacing=2.f;

void append(std::vector<V3>& path,const CityLayout& city,V3 point) {
    if (!path.empty() && rf::flatDistance(path.back(),point)<.055f) return;
    point.y=city.elevation(point.x,point.z);
    path.push_back(point);
}

V3 horizontal(V3 vector) { return rf::normalized({vector.x,0.f,vector.z}); }

using namespace route_detail;

struct Driveway {
    RoadPoint road;
    V3 mouth, outward, bay;
    const FuelSite* fuel=nullptr;
    bool outerLane{};
};

void straight(std::vector<V3>& path,const CityLayout& city,V3 a,V3 b) {
    const int count=std::max(1,int(std::ceil(rf::flatDistance(a,b)/sampleSpacing)));
    for (int i=0;i<=count;++i) append(path,city,rf::mix(a,b,float(i)/float(count)));
}

void bend(std::vector<V3>& path,const CityLayout& city,V3 start,V3 incoming,V3 end,V3 outgoing,bool fork=false) {
    const float gap=rf::flatDistance(start,end);
    const int count=std::max(2,int(std::ceil(gap/(fork?.68f:sampleSpacing*.74f))));
    const float control=fork?airport::forkControl(gap,incoming,outgoing):gap*.36f;
    const V3 a=start+incoming*control,b=end-outgoing*control;
    for (int i=0;i<=count;++i) {
        const float t=float(i)/float(count),o=1.f-t;
        append(path,city,start*(o*o*o)+a*(3.f*o*o*t)+b*(3.f*o*t*t)+end*(t*t*t));
    }
}

void followForecourt(std::vector<V3>& path,const CityLayout& city,const FuelSite& site,V3 from,bool leaving) {
    const unsigned pump=site.closestPump(from);
    const auto entry=site.lanePath(false,pump), exit=site.lanePath(true,pump);
    std::array<V3,entry.size()+exit.size()-1> lane;
    std::copy(entry.begin(),entry.end(),lane.begin());
    std::copy(exit.begin()+1,exit.end(),lane.begin()+entry.size());
    const auto end=leaving?lane.size():entry.size();
    float best=std::numeric_limits<float>::infinity();
    std::size_t next=1;
    V3 join=lane.front();
    for (std::size_t i=1;i<end;++i) {
        const auto a=lane[i-1],b=lane[i];
        const V3 ray=b-a, distance{from.x-a.x,0.f,from.z-a.z};
        const auto p=a+ray*rf::clamp(rf::dot(distance,ray)/rf::dot(ray,ray));
        const float lateral=rf::flatDistance(from,p);
        if (lateral<best) {
            best=lateral;
            join=p;
            next=i;
        }
    }
    straight(path,city,from,join);
    for (std::size_t i=next;i<end;++i) straight(path,city,path.back(),lane[i]);
}

struct DestinationApproach {
    std::optional<Driveway> driveway;
    bool parked{},onApproach{};
};

std::optional<Driveway> departureFrom(const CityLayout& city,V3 player) {
    for (const auto& garage:city.garages()) {
        const V3 d=player-garage.door;
        if (std::abs(d.y)<2.f && rf::dot(d,garage.outward)<garage.apron && garage.occupies(player))
            return Driveway{garage.approach,garage.door,garage.outward,garage.stall()};
    }
    for (const auto& site:city.fuelSites()) {
        if (!site.name.empty() && std::abs(player.y-site.forecourt.y)<2.f && site.occupies(player))
            return Driveway{site.departure,site.mouth(true),site.outward,site.bay(),&site};
    }
    return {};
}

DestinationApproach approachTo(const CityLayout& city,V3 player,const Waypoint& target) {
    if (target.motorway) {
        const auto deck=city.highway().contact(player);
        const auto& m=*target.motorway;
        const bool reached=deck && deck->section==m.section && std::abs(deck->height-player.y)<3.f &&
            (!city.highway().sections()[m.section].mainline() || deck->offset*m.side>0.f) &&
            rf::flatDistance(player,target.position)<12.f;
        return {{},reached,false};
    }
    if (target.garage) for (const auto& site:city.garages()) {
        if (rf::flatDistance(site.stall(),target.position)>=.5f) continue;
        const V3 d=player-site.door;
        const float depth=rf::dot(d,site.outward);
        const bool onApproach=std::abs(d.y)<2.f && depth>=0.f &&
            depth<=site.apron+city.streets()[site.approach.street].halfWidth &&
            std::abs(rf::dot(d,site.right))<site.entranceHalfWidth();
        return {Driveway{site.approach,site.door,site.outward,site.stall()},site.parked(player),onApproach};
    }
    if (target.fuel) for (const auto& site:city.fuelSites()) {
        if (site.name.empty() || rf::flatDistance(site.bay(),target.position)>=.5f) continue;
        const V3 d=player-site.forecourt;
        const float depth=rf::dot(d,site.outward),across=rf::dot(d,site.right);
        const bool onApproach=std::abs(d.y)<2.f &&
            ((depth<=0.f && across>-3.8f && depth>-FuelSite::laneDepth-FuelSite::aisleOffset-2.55f && site.occupies(player)) ||
             (depth>=0.f && across>0.f && depth<=site.apron+1.f &&
              std::abs(across-FuelSite::entranceOffset)<site.throatHalfWidth(depth)));
        return {Driveway{site.approach,site.mouth(false),site.outward,site.bay(),&site},site.parked(player),onApproach};
    }
    if (target.destination==DestinationKind::Hotel || target.destination==DestinationKind::Mall ||
        target.destination==DestinationKind::Store || target.destination==DestinationKind::Supermarket) {
        const auto& sites=city.destinationSites();
        const auto site=std::ranges::find_if(sites,[&](const CityDestination& place) {
            return place.name==target.name && place.kind==target.destination;
        });
        if (site!=sites.end()) {
            const auto entrance=site->entrance();
            const auto mouth=site->at(site->throatOffset(),0.f);
            const V3 d=player-mouth;
            const float depth=rf::dot(d,site->outward);
            return {Driveway{site->approach,mouth,site->outward,entrance,nullptr,true},
                rf::flatDistance(player,entrance)<3.4f && std::abs(player.y-entrance.y)<2.f,
                std::abs(d.y)<2.f && depth>=-2.f && depth<=site->apron && std::abs(rf::dot(d,site->right))<3.4f};
        }
    }
    if (std::abs(player.y-target.position.y)>=3.2f) return {};
    if (rf::flatDistance(player,target.position)<3.4f) return {{},true};
    if (target.road.street>=city.streets().size()) return {};
    const auto& road=city.streets()[target.road.street];
    const auto point=road.project(player);
    // On wide roads a driver can reach the same station from either legal lane.
    return {{},std::abs(point.along-target.road.along)<3.4f && rf::flatDistance(player,road.at(point.along))<road.halfWidth};
}

bool sharesDriveway(const std::optional<Driveway>& origin,const DestinationApproach& destination) {
    return destination.driveway && (destination.onApproach ||
        (origin && rf::flatDistance(origin->mouth,destination.driveway->mouth)<.5f));
}

int parkwayDirection(const CityLayout& city,RoadPoint point,V3 position,const Driveway* driveway) {
    if (point.street>=city.streets().size()) return 0;
    const auto& road=city.streets()[point.street];
    if (!road.dividedParkway()) return 0;
    if (driveway && driveway->fuel) return driveway->fuel->streetSide>0.f?1:-1;
    const float across=road.project(position).offset;
    return std::abs(across)>.68f?(across>0.f?1:-1):0;
}

int arrivalDirection(const CityLayout& city,const Waypoint& stop,const Driveway* driveway) {
    if (stop.motorway) return 0;
    const auto side=parkwayDirection(city,stop.road,stop.position,driveway);
    return side?side:stop.arrivalDirection;
}

float pathLength(std::span<const V3> path) {
    float length=0.f;
    for (std::size_t n=1;n<path.size();++n) length+=rf::flatDistance(path[n-1u],path[n]);
    return length;
}

float drivewayDistance(const CityLayout& city,const Driveway& driveway,V3 player,bool leaving,bool direct) {
    float length=0.f;
    if (driveway.fuel) {
        std::vector<V3> path;
        followForecourt(path,city,*driveway.fuel,leaving || direct?player:driveway.mouth,leaving);
        length=pathLength(path);
    } else length=rf::flatDistance(leaving || direct?player:driveway.bay,direct?driveway.bay:driveway.mouth);
    if (!direct) length+=rf::flatDistance(driveway.mouth,city.roadPosition(driveway.road));
    return length;
}

void followLanes(std::vector<V3>& path,const CityLayout& city,std::span<const RoadLeg> legs,
                 V3 player,const Driveway* origin,const Driveway* destination) {
    V3 tail{}, heading{};
    for (std::size_t i=0;i<legs.size();++i) {
        const auto& leg=legs[i];
        const auto& road=city.streets()[leg.section];
        const bool forward=leg.end>leg.start;
        const float sign=forward?1.f:-1.f, length=std::abs(leg.end-leg.start);
        const auto& entry=city.junctions()[road.junctions[forward?0:1]];
        const auto& exit=city.junctions()[road.junctions[forward?1:0]];
        const float cornerIn=entry.motorwayFork?airport::forkTrim(entry):entry.radius*(entry.islandRadius>0.f?1.09f:.61f);
        const float cornerOut=exit.motorwayFork?airport::forkTrim(exit):exit.radius*(exit.islandRadius>0.f?1.09f:.61f);
        const float trimIn=i>0?cornerIn:origin?9.f:0.f;
        const float trimOut=i+1<legs.size()?cornerOut:destination?9.f:0.f;
        const float start=leg.start+sign*std::min(trimIn,length*.43f);
        const float end=leg.end-sign*std::min(trimOut,length*.43f);
        const bool sideConnection=(i==0 && origin && (origin->fuel || origin->outerLane)) ||
            (i+1==legs.size() && destination && (destination->fuel || destination->outerLane));
        const float lane=road.laneCenter(forward,sideConnection?road.lanesPerDirection()-1:0);
        const V3 join=road.at(start,lane);
        const V3 tangent=road.heading(start,forward);
        if (i>0 && entry.islandRadius>0.f) {
            const bool right=rf::dot(rf::cross(heading,V3{0,1,0}),tangent)>.31f;
            for (const auto p:entry.circulation(tail,join,right?1:-1)) append(path,city,p);
        } else if (i>0) bend(path,city,tail,heading,join,tangent,entry.motorwayFork);
        else if (origin) {
            if (origin->fuel) followForecourt(path,city,*origin->fuel,player,true);
            else straight(path,city,player,origin->mouth);
            bend(path,city,origin->mouth,origin->outward,join,tangent);
        }
        const int count=std::max(1,int(std::ceil(std::abs(end-start)/sampleSpacing)));
        for (int j=0;j<=count;++j) append(path,city,road.at(rf::mix(start,end,float(j)/float(count)),lane));
        tail=road.at(end,lane);
        heading=road.heading(end,forward);
    }
    if (destination && !path.empty()) {
        bend(path,city,tail,heading,destination->mouth,destination->outward*-1.f);
        if (destination->fuel) followForecourt(path,city,*destination->fuel,destination->mouth,false);
        else straight(path,city,destination->mouth,destination->bay);
    }
}

std::optional<HighwayContact> routeDeck(const Highway& highway,V3 player) {
    auto location=highway.contact(player);
    if (!location || player.y-location->height>4.f) return {};
    const auto& sections=highway.sections();
    const auto& trunk=sections[location->section];
    if (!trunk.mainline() || trunk.ring()) return location;
    // Through ramps share the terminal mainline pavement. Past their throat,
    // switching to ramp stationing keeps the route in the current carriageway.
    for (unsigned index=0;index<sections.size();++index) {
        const auto& ramp=sections[index];
        if (!ramp.sourceTerminal || ramp.sourceHighway!=location->section || ramp.sourceMergeSide*location->offset<0.f)
            continue;
        const float distance=(location->distance-ramp.sourceMergeDistance)*Highway::travelSign(ramp.sourceMergeSide);
        if (distance<0.f || distance>ramp.length()) continue;
        const auto at=ramp.at(distance);
        const float offset=rf::dot(player-at.center,at.right);
        if (std::abs(offset)>ramp.halfWidth+.2f) continue;
        return HighwayContact{at.center.y,distance,offset,rf::cross(at.right,V3{0,1,0}),at.right,at.normal,index};
    }
    return location;
}

bool followsSameRoad(const CityLayout& city,V3 player,V3 guide) {
    const float height=std::abs(player.y-guide.y);
    if (height<1.6f && rf::flatDistance(player,guide)<4.f) return true;
    const auto& highway=city.highway();
    const auto current=routeDeck(highway,player),planned=routeDeck(highway,guide);
    if (current && planned) {
        if (std::abs(current->height-planned->height)>3.2f) return false;
        return current->section!=planned->section || !highway.sections()[current->section].mainline() ||
            current->offset*planned->offset>=0.f;
    }
    if (current || planned) return height<3.2f;
    const auto road=city.paving(player.x,player.z),next=city.paving(guide.x,guide.z);
    return !road.street || !next.street || road.street==next.street || road.junction || next.junction ||
        road.road>=0.f || next.road>=0.f;
}

void appendDeck(std::vector<V3>& path,V3 point) {
    if (path.empty() || rf::distance(point,path.back())>.055f) path.push_back(point);
}

void sampleRamp(std::vector<V3>& path,const HighwaySection& ramp,float from,float to,float offset=0.f) {
    const auto steps=std::max(1u,unsigned(std::ceil(std::abs(to-from)/sampleSpacing)));
    for (unsigned i=1;i<=steps;++i) appendDeck(path,ramp.at(rf::mix(from,to,float(i)/float(steps))).at(offset));
}

float rampOffset(const HighwaySection& ramp,float lateral) {
    if (ramp.lanes()==1u) return 0.f;
    return std::copysign(Highway::rampLaneWidth*.5f,lateral);
}

float throatOffset(const HighwaySection& host,CarriagewayPoint point,V3 lane) {
    const auto at=host.at(point.station);
    return rf::dot(lane-at.center,at.right)*point.side;
}

void sampleCarriageway(std::vector<V3>& path,const HighwaySection& road,CarriagewayPoint from,CarriagewayPoint to,
                       float initialLane,float departureLane,bool entering,bool terminal) {
    const float distance=distanceAhead(road,from,to);
    if (distance<.05f) return;
    const auto blend=[](float t) { t=rf::clamp(t); return t*t*(3.f-2.f*t); };
    constexpr float outer=Highway::laneCenter(Highway::lanesPerDirection-1u);
    const float direction=Highway::travelSign(from.side);
    const float auxiliaryLength=Highway::accelerationLength(from.section);
    const float taperLength=Highway::taperLength(from.section);
    const auto count=std::max(1u,unsigned(std::ceil(distance/sampleSpacing)));
    for (unsigned i=1;i<=count;++i) {
        const float d=distance*float(i)/float(count);
        const auto at=road.at(road.station(from.station+direction*d));
        const float leaveAcceleration=entering?blend((d-auxiliaryLength)/taperLength):blend(d/85.f);
        const float useDeceleration=terminal?blend((d-distance+Highway::terminalTaperLength)/Highway::terminalTaperLength):
            blend((d-distance+auxiliaryLength+taperLength)/taperLength);
        // A junction's exact 3D throat anchor belongs at the join only.
        // Match the traffic lane spacing until the actual merge taper begins.
        const float incoming=entering?Highway::auxiliaryCenterAt(initialLane,d):initialLane;
        const float outgoing=terminal?departureLane:Highway::auxiliaryCenterAt(departureLane,distance-d);
        const float lane=rf::mix(rf::mix(incoming,outer,leaveAcceleration),outgoing,useDeceleration);
        const float available=std::abs(road.edge(at,from.side))-Highway::rampClearance;
        appendDeck(path,at.at(from.side*std::min(lane,available)));
    }
}

void traceRoute(std::vector<V3>& path,const CityLayout& city,std::span<const RoadLeg> legs,V3 player,
                const Driveway* origin,const Driveway* destination,const std::optional<HighwayContact>& deck) {
    const auto& motorway=city.highway().sections();
    const auto sectionOffset=[&](std::size_t index) {
        const auto& leg=legs[index];
        const auto& ramp=motorway[leg.section];
        if (index==0u && deck && leg.section==deck->section) return rampOffset(ramp,deck->offset);
        if (!ramp.connector()) return 0.f;
        if (ramp.regionalLink()) return -.5f*Highway::rampLaneWidth;
        const CarriagewayPoint source{ramp.sourceHighway,ramp.sourceMergeDistance,ramp.sourceMergeSide};
        return rampOffset(ramp,throatOffset(motorway[source.section],source,ramp.stations.front().center)-
            Highway::laneCenter(Highway::lanesPerDirection-1u));
    };
    if (deck && !legs.empty()) {
        player.y=deck->height;
        appendDeck(path,player);
    }
    for (std::size_t i=0;i<legs.size();) {
        const auto& first=legs[i];
        const auto old=i;
        if (first.surface==RouteSurface::Street) {
            while (i<legs.size() && legs[i].surface==RouteSurface::Street) ++i;
            followLanes(path,city,legs.subspan(old,i-old),player,old==0?origin:nullptr,i==legs.size()?destination:nullptr);
        } else if (first.surface==RouteSurface::Ramp) {
            const auto& road=motorway[first.section];
            const float offset=sectionOffset(i);
            ++i;
            while (i<legs.size() && legs[i].surface==RouteSurface::Ramp && legs[i].section==first.section) ++i;
            const float end=legs[i-1].end;
            if (road.regionalLink()) {
                const bool joining=old && legs[old-1].surface==RouteSurface::Ramp;
                const bool leaving=i<legs.size() && legs[i].surface==RouteSurface::Ramp;
                const auto n=std::max(1u,unsigned(std::ceil((end-first.start)/sampleSpacing)));
                for (unsigned j=0;j<=n;++j) {
                    const float s=rf::mix(first.start,end,float(j)/float(n));
                    const float left=joining?rf::clamp(1.f-(s-first.start)/180.f):0.f;
                    const float right=leaving?rf::clamp(1.f-(end-s)/180.f):0.f;
                    const float t=std::max(left,right);
                    const auto at=road.at(s);
                    const float lane=rf::mix(rf::mix(offset,-.5f*Highway::rampLaneWidth,rf::clamp((s-first.start)/54.f)),
                        -Highway::linkAuxiliaryCenter,t*t*(3.f-2.f*t));
                    appendDeck(path,at.at(std::max(lane,road.edge(at,-1.f)+Highway::rampClearance)));
                }
            } else {
                appendDeck(path,road.at(first.start).at(offset));
                sampleRamp(path,road,first.start,end,offset);
            }
        } else {
            // Merge consecutive edges on the same carriageway. Lane changes
            // start at real ramp mouths even when the path passes other exits.
            ++i;
            while (i<legs.size() && legs[i].surface==RouteSurface::Mainline &&
                   legs[i].section==first.section && legs[i].side==first.side) ++i;
            const auto& road=motorway[first.section];
            const CarriagewayPoint start{first.section,first.start,first.side},
                finish{first.section,legs[i-1].end,first.side};
            float entryLane=Highway::laneCenter(0),exitLane=Highway::laneCenter(Highway::lanesPerDirection-1u);
            bool entering=false,terminal=false;
            if (old>0u && legs[old-1].surface==RouteSurface::Ramp) {
                const auto& ramp=motorway[legs[old-1].section];
                entryLane=throatOffset(road,start,ramp.stations.back().at(sectionOffset(old-1)));
                entering=!ramp.mergeTerminal;
            } else if (deck && old==0u) entryLane=std::max(std::abs(deck->offset),entryLane);
            if (i<legs.size() && legs[i].surface==RouteSurface::Ramp) {
                const auto& ramp=motorway[legs[i].section];
                const auto& throat=ramp.connector()?ramp.stations.front():ramp.stations.back();
                exitLane=throatOffset(road,finish,throat.at(sectionOffset(i)));
                terminal=ramp.sourceTerminal;
            }
            sampleCarriageway(path,road,start,finish,entryLane,exitLane,entering,terminal);
        }
    }
}

void layMarks(std::span<const V3> path,std::vector<float>& stations,std::vector<RouteMark>& marks) {
    if (path.empty()) return;
    stations.push_back(0.f);
    float next=2.55f;
    for (std::size_t i=1;i<path.size();++i) {
        const V3 from=path[i-1],to=path[i];
        const float span=rf::flatDistance(from,to);
        const float travelled=stations.back();
        stations.push_back(travelled+span);
        while (span>.045f && next<=stations.back()) {
            const float t=(next-travelled)/span;
            const V3 first=horizontal(to-path[i>1?i-2:i-1]);
            const V3 last=horizontal(path[std::min(i+1,path.size()-1)]-from);
            marks.push_back({rf::mix(from,to,t),horizontal(rf::mix(first,last,t)),next});
            next+=5.45f;
        }
    }
}
}

std::vector<std::array<std::optional<HighwayEntranceDirection>,2>> highwayEntranceDirections(const CityLayout& city) {
    const auto& roads=city.streets();
    const auto& junctions=city.junctions();
    std::vector<std::array<std::optional<HighwayEntranceDirection>,2>> plans(roads.size());
    using Candidate=std::pair<float,unsigned>;
    std::priority_queue<Candidate,std::vector<Candidate>,std::greater<>> next;
    for (const auto& ramp:city.highway().sections()) {
        if (ramp.mainline() || ramp.connector() || !ramp.entrance) continue;
        auto& plan=plans[ramp.street][1];
        if (plan) continue;
        plan=HighwayEntranceDirection{ramp.street,ramp.street,0.f};
        next.emplace(0.f,ramp.street*2u+1u);
    }
    // Work back from each entrance along legal incoming streets. Keeping the arrival
    // direction in the state prevents a guide from sending drivers back where they came from.
    while (!next.empty()) {
        const auto [distance,state]=next.top();
        next.pop();
        const unsigned branch=state/2u;
        const bool forward=state%2u!=0u;
        const auto plan=*plans[branch][forward];
        if (distance>plan.distance) continue;
        const auto junction=roads[branch].junctions[!forward];
        const float total=distance+(branch==plan.entrance?0.f:roads[branch].length);
        for (const auto approach:junctions[junction].streets) {
            const auto& arriving=roads[approach];
            const bool arrivesForward=arriving.junctions[1]==junction;
            if (approach==branch || arriving.rampDirection || arriving.kind==StreetKind::Drag ||
                arriving.access!=CityStreet::AirportAccess::Public ||
                (arriving.travelDirection() && !arrivesForward)) continue;
            auto& previous=plans[approach][arrivesForward];
            if (previous && total>=previous->distance) continue;
            previous=HighwayEntranceDirection{branch,plan.entrance,total};
            next.emplace(total,approach*2u+unsigned(arrivesForward));
        }
    }
    return plans;
}

std::vector<V3> motorwayRacePath(const CityLayout& city,unsigned entrance,unsigned exit,bool loop) {
    const auto& highway=city.highway().sections();
    const auto& entry=highway[entrance];
    const auto& leave=highway[exit];
    const auto& entryStreet=city.streets()[entry.street];
    const auto& exitStreet=city.streets()[leave.street];
    const unsigned startJunction=entryStreet.junctions[0],endJunction=exitStreet.junctions[0];
    const auto approach=[&](unsigned junction,unsigned feeder,bool arriving) {
        const auto& node=city.junctions()[junction];
        const auto eligible=[&](unsigned street) {
            const auto& road=city.streets()[street];
            return street!=feeder && !road.rampDirection && road.length>42.f;
        };
        const auto best=std::ranges::find_if(node.streets,eligible);
        const unsigned id=best==node.streets.end()?feeder:*best;
        const auto& street=city.streets()[id];
        const float atJunction=junction==street.junctions[0]?0.f:street.length;
        const float distance=std::min(street.length*.86f,126.f);
        const float away=atJunction==0.f?distance:street.length-distance;
        return RoadLeg{id,arriving?away:atJunction,arriving?atJunction:away};
    };
    const auto start=approach(startJunction,entry.street,true);
    const auto finish=approach(endJunction,leave.street,false);
    std::vector<RoadLeg> legs{
        start,{entry.street,0.f,entryStreet.length},
        {entrance,0.f,entry.length(),0.f,RouteSurface::Ramp},
        {entry.mergeHighway,entry.mergeDistance,leave.mergeDistance,entry.mergeSide,RouteSurface::Mainline},
        {exit,leave.length(),0.f,0.f,RouteSurface::Ramp},{leave.street,exitStreet.length,0.f},finish
    };
    if (loop) {
        // Continue to the end of the exit road, then use the directed street and motorway graph
        // to reach the approach from the far end, keeping the course tangent at the start line.
        const auto& out=city.streets()[finish.section];
        const auto& in=city.streets()[start.section];
        const float outEnd=finish.end>finish.start?out.length:0.f;
        const float inEnd=start.end>start.start?0.f:in.length;
        legs.back().end=outEnd;
        const auto back=shortestRoute(city,{finish.section,outEnd},{start.section,inEnd},{});
        if (back.empty() && out.junctions[outEnd>0.f]!=in.junctions[inEnd>0.f])
            throw std::logic_error("A mixed motorway course has no return route");
        legs.insert(legs.end(),back.begin(),back.end());
        legs.push_back({start.section,inEnd,start.start});
        // An endpoint at a junction can produce a redundant out-and-back pair.
        // Overlapping checkpoints make progress ambiguous on the return lap.
        std::size_t written=0;
        for (const RoadLeg leg:legs) {
            if (leg.surface==RouteSurface::Street) {
                if (std::abs(leg.start-leg.end)<.01f) continue;
                if (written) {
                    const auto& prev=legs[written-1];
                    if (prev.surface==leg.surface && prev.section==leg.section &&
                        std::abs(prev.start-leg.end)<.01f && std::abs(prev.end-leg.start)<.01f) {
                        --written;
                        continue;
                    }
                }
            }
            legs[written++]=leg;
        }
        legs.resize(written);
    }
    const auto startPosition=city.streets()[start.section].at(start.start);
    std::vector<V3> path;
    traceRoute(path,city,legs,startPosition,nullptr,nullptr,{});
    return path;
}

std::vector<float> routeDistances(const CityLayout& city,V3 player,std::span<const Waypoint> destinations) {
    const auto origin=departureFrom(city,player);
    const auto deck=origin?std::nullopt:routeDeck(city.highway(),player);
    const auto start=origin?origin->road:deck?RoadPoint{}:city.nearestRoad(player,true);
    const float departure=origin?drivewayDistance(city,*origin,player,true,false):
        deck?0.f:rf::flatDistance(player,city.roadPosition(start));
    std::vector<RouteEndpoint> roads;
    std::vector<DestinationApproach> approaches;
    roads.reserve(destinations.size());
    approaches.reserve(destinations.size());
    for (const auto& place:destinations) {
        const auto& arrival=approaches.emplace_back(approachTo(city,player,place));
        roads.push_back({place.road,arrivalDirection(city,place,arrival.driveway?&*arrival.driveway:nullptr),place.motorway});
    }
    const int direction=deck?0:parkwayDirection(city,start,player,origin?&*origin:nullptr);
    auto distances=fastestRouteDistances(city,{start,direction},roads,deck);
    for (std::size_t i=0;i<destinations.size();++i) {
        const auto& arrival=approaches[i];
        if (arrival.parked) distances[i]=0.f;
        else if (sharesDriveway(origin,arrival)) distances[i]=drivewayDistance(city,*arrival.driveway,player,false,true);
        else if (std::isfinite(distances[i])) {
            distances[i]+=departure;
            if (arrival.driveway) distances[i]+=drivewayDistance(city,*arrival.driveway,player,false,false);
        }
    }
    return distances;
}

void Navigation::select(const CityLayout& city,V3 player,Waypoint target) {
    if (target_ && !arrived_ && !unavailable() && target_->garage==target.garage && target_->fuel==target.fuel &&
        target_->event==target.event && target_->destination==target.destination &&
        target_->arrivalDirection==target.arrivalDirection &&
        rf::distance(target_->position,target.position)<.25f) {
        update(city,player);
        return;
    }
    clear();
    target_=target;
    update(city,player);
}

void Navigation::clear() {
    target_.reset();
    clearPath();
    failedPlanAt_.reset();
    arrived_=false;
    ++revision_;
}

void Navigation::clearPath() {
    path_.clear();
    stations_.clear();
    marks_.clear();
    segment_=0;
    station_=remaining_=0.f;
}

bool Navigation::follow(V3 player,float movement) {
    if (path_.size()<2) return false;
    // Search locally so a junction or adjacent return leg cannot steal the active route.
    const float reach=movement+16.f;
    const auto first=std::lower_bound(stations_.begin()+1,stations_.end(),station_-reach);
    const auto last=std::upper_bound(first,stations_.end(),station_+reach);
    float best=std::numeric_limits<float>::infinity(),distance=station_;
    std::size_t segment=segment_;
    for (auto it=first;it!=last;++it) {
        const auto end=std::size_t(it-stations_.begin());
        const V3 from=path_[end-1],to=path_[end],delta{to.x-from.x,0.f,to.z-from.z};
        const float span=rf::dot(delta,delta);
        if (span<.0001f) continue;
        const float t=rf::clamp(rf::dot(player-from,delta)/span);
        const auto point=rf::mix(from,to,t);
        const float along=rf::mix(stations_[end-1],*it,t);
        const float vertical=point.y-player.y;
        const float sideways=rf::flatDistance(player,point);
        const float cost=sideways*sideways+4.f*vertical*vertical+.0001f*(along-station_)*(along-station_);
        if (cost>=best) continue;
        best=cost;
        segment=end-1;
        distance=along;
    }
    constexpr float corridor=17.5f;
    if (best>corridor*corridor) return false;
    segment_=segment;
    station_=distance;
    remaining_=stations_.back()-station_;
    return true;
}

void Navigation::update(const CityLayout& city,V3 player) {
    if (!target_) return;
    const float distanceToTarget=rf::flatDistance(player,target_->position);
    const float movement=rf::flatDistance(lastPosition_,player);
    if (!path_.empty() && movement<.035f && std::abs(lastPosition_.y-player.y)<.06f) return;
    const auto arrival=approachTo(city,player,*target_);
    const auto& destination=arrival.driveway;
    const bool atTarget=arrival.parked;
    if (atTarget) {
        if (!arrived_) ++revision_;
        arrived_=true;
        clearPath();
        failedPlanAt_.reset();
        return;
    }
    if (arrived_) {
        if (distanceToTarget>22.f) clear();
        return;
    }

    if (failedPlanAt_ && rf::flatDistance(*failedPlanAt_,player)<6.f && std::abs(failedPlanAt_->y-player.y)<1.5f)
        return;
    lastPosition_=player;
    if (follow(player,movement) && followsSameRoad(city,player,path_[segment_])) return;

    clearPath();
    ++revision_;
    const auto origin=departureFrom(city,player);
    if (sharesDriveway(origin,arrival)) {
        if (destination->fuel) followForecourt(path_,city,*destination->fuel,player,false);
        else straight(path_,city,player,destination->bay);
    } else {
        const auto deck=origin?std::nullopt:routeDeck(city.highway(),player);
        const auto start=origin?origin->road:deck?RoadPoint{}:city.nearestRoad(player,true);
        const int from=deck?0:parkwayDirection(city,start,player,origin?&*origin:nullptr);
        const int to=arrivalDirection(city,*target_,destination?&*destination:nullptr);
        const auto legs=fastestRoute(city,{start,from},{target_->road,to,target_->motorway},deck);
        traceRoute(path_,city,legs,player,origin?&*origin:nullptr,destination?&*destination:nullptr,deck);
        if (target_->ramp && !path_.empty() && rf::flatDistance(path_.back(),target_->position)<.3f)
            appendDeck(path_,target_->position);
    }
    if (path_.size()<2) {
        clearPath();
        failedPlanAt_=player;
        return;
    }
    failedPlanAt_.reset();
    layMarks(path_,stations_,marks_);
    remaining_=stations_.empty()?0.f:stations_.back();
}

RouteCue Navigation::cue() const {
    if (path_.size()<2 || segment_+1>=path_.size()) return {};
    const V3 incoming=horizontal(path_[segment_+1]-path_[segment_]);
    std::size_t begin=segment_;
    for (std::size_t i=begin+1;i<path_.size();++i) {
        const float distance=stations_[i]-station_;
        float window=stations_[i]-std::max(stations_[begin],station_);
        while (begin+1<i && window>20.f) {
            ++begin;
            window=stations_[i]-stations_[begin];
        }
        const V3 before=horizontal(path_[begin+1]-path_[begin]);
        const V3 after=horizontal(path_[i]-path_[i-1]);
        if (rf::dot(before,after)<.89f) return {before,after,distance-window*.36f,true};
    }
    return {incoming,incoming,remaining_,false};
}
}
