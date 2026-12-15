#include <algorithm>
#include "navigation.hpp"

#include <functional>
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

enum class RouteSurface { Street, Mainline, Ramp };
struct RoadLeg {
    unsigned section;
    float start,end,side{};
    RouteSurface surface=RouteSurface::Street;
};

bool permits(const CityStreet& road,float start,float end) {
    return (end-start)*float(road.rampDirection)>=-.01f;
}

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

void bend(std::vector<V3>& path,const CityLayout& city,V3 start,V3 incoming,V3 end,V3 outgoing) {
    const float gap=rf::flatDistance(start,end);
    const int count=std::max(2,int(std::ceil(gap/(sampleSpacing*.74f))));
    const V3 a=start+incoming*(gap*.36f), b=end-outgoing*(gap*.36f);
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

void followLanes(std::vector<V3>& path,const CityLayout& city,std::span<const RoadLeg> legs,
                 V3 player,const Driveway* origin,const Driveway* destination) {
    V3 tail{}, heading{};
    for (std::size_t i=0;i<legs.size();++i) {
        const auto& leg=legs[i];
        const auto& road=city.streets()[leg.section];
        const bool forward=leg.end>leg.start;
        const float sign=forward?1.f:-1.f, length=std::abs(leg.end-leg.start);
        const float cornerIn=city.junctions()[road.junctions[forward?0:1]].radius*.61f;
        const float cornerOut=city.junctions()[road.junctions[forward?1:0]].radius*.61f;
        const float trimIn=i>0?cornerIn:origin?9.f:0.f;
        const float trimOut=i+1<legs.size()?cornerOut:destination?9.f:0.f;
        const float start=leg.start+sign*std::min(trimIn,length*.43f);
        const float end=leg.end-sign*std::min(trimOut,length*.43f);
        const bool sideConnection=(i==0 && origin && (origin->fuel || origin->outerLane)) ||
            (i+1==legs.size() && destination && (destination->fuel || destination->outerLane));
        const float lane=road.laneCenter(forward,sideConnection?road.lanesPerDirection()-1:0);
        const V3 join=road.at(start,lane);
        const V3 tangent=road.heading(start,forward);
        if (i>0) bend(path,city,tail,heading,join,tangent);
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

struct CarriagewayPoint { unsigned section; float station,side; };

float distanceAhead(const HighwaySection& road,CarriagewayPoint from,CarriagewayPoint to) {
    const float distance=(to.station-from.station)*Highway::travelSign(from.side);
    if (distance>=0.f) return distance;
    return road.ring()?distance+road.length():std::numeric_limits<float>::infinity();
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

std::vector<RoadLeg> shortestRoute(const CityLayout& city,RoadPoint from,RoadPoint to,
                                   const std::optional<HighwayContact>& deck) {
    const auto& roads=city.streets();
    const auto& nodes=city.junctions();
    const auto& motorway=city.highway().sections();
    if (to.street>=roads.size() || !std::isfinite(to.along)) return {};
    to.along=std::clamp(to.along,0.f,roads[to.street].length);
    const unsigned source=unsigned(nodes.size()), target=source+1u;
    struct Edge { unsigned node; RoadLeg leg; float metres; };
    std::vector<std::vector<Edge>> links(target+1u);
    const auto link=[&](unsigned a,unsigned b,RoadLeg leg,float length) {
        links[a].push_back({b,leg,length});
    };
    struct Station { float along; unsigned node; };
    std::vector<std::array<std::vector<Station>,2>> stations(motorway.size());
    const auto carriagewayNode=[&](CarriagewayPoint point) {
        const auto along=motorway[point.section].station(point.station);
        auto& stops=stations[point.section][point.side>0.f];
        const auto found=std::ranges::find_if(stops,[&](const Station& stop) {return std::abs(stop.along-along)<.001f;});
        if (found!=stops.end()) return found->node;
        const auto node=unsigned(links.size());
        links.emplace_back();
        stops.push_back({along,node});
        return node;
    };
    const auto mouth=[&](const HighwaySection& ramp) {return roads[ramp.street].junctions[1];};
    const auto merge=[&](const HighwaySection& ramp) {
        return carriagewayNode({ramp.mergeHighway,ramp.mergeDistance,ramp.mergeSide});
    };
    for (unsigned index=0;index<motorway.size();++index) {
        const auto& ramp=motorway[index];
        if (ramp.mainline()) continue;
        const auto joined=merge(ramp);
        if (ramp.connector()) {
            const auto entry=carriagewayNode({ramp.sourceHighway,ramp.sourceMergeDistance,ramp.sourceMergeSide});
            link(entry,joined,{index,0.f,ramp.length(),0.f,RouteSurface::Ramp},ramp.length());
        } else if (ramp.entrance) {
            link(mouth(ramp),joined,{index,0.f,ramp.length(),0.f,RouteSurface::Ramp},ramp.length());
        } else {
            link(joined,mouth(ramp),{index,ramp.length(),0.f,0.f,RouteSurface::Ramp},ramp.length());
        }
    }

    const auto& last=roads[to.street];
    for (unsigned end=0;end<2;++end) {
        const float station=end?last.length:0.f;
        if (permits(last,station,to.along))
            link(last.junctions[end],target,{to.street,station,to.along},std::abs(to.along-station));
    }
    if (deck) {
        const auto& section=motorway[deck->section];
        if (section.mainline()) {
            const float side=std::copysign(1.f,deck->offset);
            const auto current=carriagewayNode({deck->section,deck->distance,side});
            // A zero-length mainline leg connects the search source to its exact position.
            link(source,current,{deck->section,deck->distance,deck->distance,side,RouteSurface::Mainline},0.f);
        } else {
            const bool leave=!(section.entrance || section.connector());
            const float finish=leave?0.f:section.length();
            link(source,leave?mouth(section):merge(section),
                {deck->section,deck->distance,finish,0.f,RouteSurface::Ramp},std::abs(finish-deck->distance));
        }
    } else {
        const auto& first=roads[from.street];
        for (unsigned end=0;end<2;++end) {
            const float station=end?first.length:0.f;
            if (permits(first,from.along,station))
                link(source,first.junctions[end],{from.street,from.along,station},std::abs(station-from.along));
        }
        if (from.street==to.street && permits(first,from.along,to.along))
            link(source,target,{from.street,from.along,to.along},std::abs(to.along-from.along));
    }

    // Only the adjacent ramp attachment in the legal direction is a direct
    // carriageway edge, with a wraparound edge on each side of the Beltway.
    for (unsigned section=0;section<stations.size();++section) for (const float side:{-1.f,1.f}) {
        auto& stops=stations[section][side>0.f];
        if (stops.size()<2) continue;
        const float direction=Highway::travelSign(side);
        std::ranges::sort(stops,[=](const Station& a,const Station& b) {return direction*a.along<direction*b.along;});
        const auto& road=motorway[section];
        const auto add=[&](const Station& a,const Station& b) {
            const auto distance=distanceAhead(road,{section,a.along,side},{section,b.along,side});
            link(a.node,b.node,{section,a.along,b.along,side,RouteSurface::Mainline},distance);
        };
        for (std::size_t n=1;n<stops.size();++n) add(stops[n-1],stops[n]);
        if (road.ring()) add(stops.back(),stops.front());
    }

    using Candidate=std::pair<float,unsigned>;
    std::priority_queue<Candidate,std::vector<Candidate>,std::greater<Candidate>> next;
    std::vector<float> distances(links.size(),std::numeric_limits<float>::infinity());
    std::vector<std::optional<Edge>> previous(links.size());
    distances[source]=0.f;
    next.emplace(0.f,source);
    while (!next.empty()) {
        const auto [distance,node]=next.top();
        next.pop();
        if (node==target) break;
        if (distance>distances[node]) continue;
        const auto visit=[&](Edge candidate) {
            const auto pending=distance+candidate.metres;
            if (pending>=distances[candidate.node]) return;
            distances[candidate.node]=pending;
            previous[candidate.node]=Edge{node,candidate.leg,candidate.metres};
            next.emplace(pending,candidate.node);
        };
        if (node<nodes.size()) for (const auto street:nodes[node].streets) {
            const auto& road=roads[street];
            const bool forward=node==road.junctions[0];
            const float a=forward?0.f:road.length,b=forward?road.length:0.f;
            if (permits(road,a,b)) visit({road.junctions[forward?1:0],{street,a,b},road.length});
        }
        for (const auto& candidate:links[node]) visit(candidate);
    }
    if (!previous[target]) return {};
    std::vector<RoadLeg> legs;
    for (auto node=target;node!=source;node=previous[node]->node)
        if (previous[node]->metres>.04f) legs.push_back(previous[node]->leg);
    std::ranges::reverse(legs);
    return legs;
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
        const float lane=rf::mix(rf::mix(initialLane,outer,leaveAcceleration),departureLane,useDeceleration);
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
            appendDeck(path,road.at(first.start).at(offset));
            sampleRamp(path,road,first.start,first.end,offset);
            ++i;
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
            if (approach==branch || arriving.rampDirection || arriving.kind==StreetKind::Drag) continue;
            const bool arrivesForward=arriving.junctions[1]==junction;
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
    }
    const auto startPosition=city.streets()[start.section].at(start.start);
    std::vector<V3> path;
    traceRoute(path,city,legs,startPosition,nullptr,nullptr,{});
    return path;
}

void Navigation::select(const CityLayout& city,V3 player,Waypoint target) {
    if (target_ && !arrived_ && !unavailable() && target_->garage==target.garage && target_->fuel==target.fuel &&
        target_->event==target.event && target_->destination==target.destination &&
        rf::flatDistance(target_->position,target.position)<.25f) {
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
    std::optional<Driveway> origin,destination;
    bool parked=false,onApproach=false;
    for (const auto& garage:city.garages()) {
        const Driveway driveway{garage.approach,garage.door,garage.outward,garage.stall()};
        const V3 d=player-garage.door;
        const float depth=rf::dot(d,garage.outward);
        if (target_->garage && rf::flatDistance(garage.stall(),target_->position)<.5f) {
            destination=driveway;
            parked=garage.parked(player);
            onApproach=std::abs(d.y)<2.f && depth>=0.f && depth<=garage.apron+city.streets()[garage.approach.street].halfWidth &&
                std::abs(rf::dot(d,garage.right))<garage.entranceHalfWidth();
        }
        if (depth<garage.apron && garage.occupies(player) && std::abs(d.y)<2.f) origin=driveway;
    }
    for (const auto& site:city.fuelSites()) {
        if (site.name.empty()) continue;
        const V3 d=player-site.forecourt;
        const float depth=rf::dot(d,site.outward),across=rf::dot(d,site.right);
        if (target_->fuel && rf::flatDistance(site.bay(),target_->position)<.5f) {
            destination=Driveway{site.approach,site.mouth(false),site.outward,site.bay(),&site};
            parked=site.parked(player);
            onApproach=std::abs(d.y)<2.f &&
                ((depth<=0.f && across>-3.8f && depth>-FuelSite::laneDepth-FuelSite::aisleOffset-2.55f && site.occupies(player)) ||
                 (depth>=0.f && across>0.f && depth<=site.apron+1.f &&
                  std::abs(across-FuelSite::entranceOffset)<site.throatHalfWidth(depth)));
        }
        if (site.occupies(player) && std::abs(d.y)<2.f)
            origin=Driveway{site.departure,site.mouth(true),site.outward,site.bay(),&site};
    }
    if (target_->destination==DestinationKind::Hotel || target_->destination==DestinationKind::Mall) {
        const auto& sites=city.destinationSites();
        const auto site=std::ranges::find_if(sites,[&](const CityDestination& place) {
            return place.name==target_->name && place.kind==target_->destination;
        });
        if (site!=sites.end()) {
            const auto entrance=site->entrance();
            const auto mouth=site->at(site->throatOffset(),0.f);
            destination=Driveway{site->approach,mouth,site->outward,entrance,nullptr,true};
            const V3 d=player-mouth;
            const float depth=rf::dot(d,site->outward);
            parked=distanceToTarget<3.4f && std::abs(player.y-entrance.y)<2.f;
            onApproach=std::abs(d.y)<2.f && depth>=-2.f && depth<=site->apron &&
                std::abs(rf::dot(d,site->right))<3.4f;
        }
    }
    const bool atTarget=destination?parked:distanceToTarget<3.4f && std::abs(player.y-target_->position.y)<3.2f;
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
    if (follow(player,movement)) return;

    clearPath();
    ++revision_;
    const bool sameDriveway=origin && destination && rf::flatDistance(origin->mouth,destination->mouth)<.5f;
    if (destination && (sameDriveway || onApproach)) {
        if (destination->fuel) followForecourt(path_,city,*destination->fuel,player,false);
        else straight(path_,city,player,destination->bay);
    } else {
        const auto deck=origin?std::nullopt:routeDeck(city.highway(),player);
        const auto start=origin?origin->road:deck?RoadPoint{}:city.nearestRoad(player);
        const auto legs=shortestRoute(city,start,target_->road,deck);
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
