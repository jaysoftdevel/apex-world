#include "road_routes.hpp"
#include "road_rules.hpp"

#include <functional>
#include <limits>
#include <queue>

namespace relay::route_detail {

float distanceAhead(const HighwaySection& road,CarriagewayPoint from,CarriagewayPoint to) {
    const float distance=(to.station-from.station)*Highway::travelSign(from.side);
    if (distance>=0.f) return distance;
    return road.ring()?distance+road.length():std::numeric_limits<float>::infinity();
}

namespace {
constexpr float unreachable=std::numeric_limits<float>::infinity();
constexpr unsigned noNode=~0u;

bool permits(const CityStreet& road,float start,float end) {
    return (end-start)*float(road.travelDirection())>=-.01f;
}

struct Edge {
    unsigned node;
    RoadLeg leg;
    float metres,seconds;
};

struct Network {
    struct Station { float along; unsigned node; };
    const CityLayout& city;
    std::vector<std::vector<Edge>> links;
    std::vector<std::array<std::vector<Station>,2>> stations;
    std::vector<unsigned> rampMerges;
    std::vector<std::array<unsigned,2>> parkwayNodes;
    struct StreetTime {
        float sampleWidth{};
        std::vector<float> cumulative;
        float at(float station) const {
            const float sample=rf::clamp(station/sampleWidth,0.f,float(cumulative.size()-1u));
            const auto index=std::min(std::size_t(sample),cumulative.size()-2u);
            return rf::mix(cumulative[index],cumulative[index+1u],sample-float(index));
        }
    };
    std::vector<StreetTime> streetTimes;

    explicit Network(const CityLayout& layout) : city(layout),links(city.junctions().size()),
        stations(city.highway().sections().size()),rampMerges(stations.size(),noNode),
        parkwayNodes(city.junctions().size(),std::array{noNode,noNode}),streetTimes(city.streets().size()) {
        const auto& roads=city.streets();
        const auto& sections=city.highway().sections();
        for (unsigned index=0;index<city.junctions().size();++index) {
            const auto& junction=city.junctions()[index];
            const auto& ends=junction.streets;
            if (!junction.motorwayFork &&
                (ends.size()!=2u || !roads[ends[0]].dividedParkway() || !roads[ends[1]].dividedParkway())) continue;
            for (auto& node:parkwayNodes[index]) {
                node=unsigned(links.size());
                links.emplace_back();
            }
        }
        for (unsigned index=0;index<roads.size();++index) {
            const auto& road=roads[index];
            if (road.access!=CityStreet::AirportAccess::Public) continue;
            // Narrow side streets feeding the raceway arterial have short
            // sight lines and driveway turns. Estimate their moving speed
            // separately from the district-wide posted speed limit.
            const bool sideStreet=road.outskirts && (road.kind==StreetKind::Local || road.kind==StreetKind::Orchard) &&
                !road.rampDirection && road.halfWidth<6.5f && std::ranges::any_of(road.junctions,[&](unsigned j) {
                    return std::ranges::any_of(city.junctions()[j].streets,[&](unsigned id) {
                        return roads[id].northstarDirection!=0;
                    });
                });
            auto& time=streetTimes[index];
            const unsigned steps=std::max(1u,unsigned(std::ceil(road.length/12.f)));
            time.sampleWidth=road.length/float(steps);
            time.cumulative.resize(steps+1u);
            for (unsigned step=0;step<steps;++step) {
                const float along=(float(step)+.5f)*time.sampleWidth;
                const float posted=float(road.rampDirection?50u:streetSpeedLimitKph(city,road.at(along)))/3.6f;
                const auto before=road.heading(along-7.f,true),after=road.heading(along+7.f,true);
                const float turn=std::acos(rf::clamp(rf::dot(before,after),-1.f,1.f));
                const float curveSpeed=std::sqrt(38.f/std::max(.012f,turn));
                const float speed=std::min(posted*.93f,sideStreet?std::min(curveSpeed,30.f/3.6f):curveSpeed);
                time.cumulative[step+1u]=time.cumulative[step]+time.sampleWidth/speed;
            }
            for (const bool forward:{true,false}) {
                const float start=forward?0.f:road.length,end=forward?road.length:0.f;
                if (permits(road,start,end))
                    links[streetNode(road,!forward,forward)].push_back(streetEdge(index,start,end,true));
            }
        }
        const auto carriagewayNode=[&](unsigned section,float along,float side) {
            along=sections[section].station(along);
            auto& stops=stations[section][side>0.f];
            const auto existing=std::ranges::find_if(stops,[&](Station stop) {return std::abs(stop.along-along)<.001f;});
            if (existing!=stops.end()) return existing->node;
            const auto node=static_cast<unsigned>(links.size());
            links.emplace_back();
            stops.push_back({along,node});
            return node;
        };
        for (unsigned index=0;index<sections.size();++index) {
            const auto& ramp=sections[index];
            if (ramp.mainline()) continue;
            const auto merge=carriagewayNode(ramp.mergeHighway,ramp.mergeDistance,ramp.mergeSide);
            rampMerges[index]=merge;
            const auto access=ramp.connector()?carriagewayNode(ramp.sourceHighway,ramp.sourceMergeDistance,ramp.sourceMergeSide):
                roads[ramp.street].junctions[1];
            const float length=ramp.length();
            if (ramp.connector()) {
                // Add intermediate stops for local access on a directional link.
                stations[index][0].push_back({0.f,access});
                stations[index][0].push_back({length,merge});
            } else if (ramp.entrance) links[access].push_back(rampEdge(index,merge,0.f,length));
            else links[merge].push_back(rampEdge(index,access,length,0.f));
        }
        for (unsigned index=0;index<sections.size();++index) for (const float side:{-1.f,1.f}) {
            auto& stops=stations[index][side>0.f];
            if (stops.size()<2) continue;
            const float direction=Highway::travelSign(side);
            std::ranges::sort(stops,[=](Station a,Station b) {return direction*a.along<direction*b.along;});
            const auto add=[&](Station a,Station b) {
                if (sections[index].connector()) {
                    links[a.node].push_back(rampEdge(index,b.node,a.along,b.along));
                    return;
                }
                const float metres=distanceAhead(sections[index],{index,a.along,side},{index,b.along,side});
                links[a.node].push_back({b.node,{index,a.along,b.along,side,RouteSurface::Mainline},metres,
                    metres/mainlineSpeed(sections[index])});
            };
            for (std::size_t n=1;n<stops.size();++n) add(stops[n-1],stops[n]);
            if (sections[index].ring()) add(stops.back(),stops.front());
        }
    }

    static float mainlineSpeed(const HighwaySection& road) { return float(motorwaySpeedLimitKph(road))*.93f/3.6f; }

    unsigned streetNode(const CityStreet& road,bool last,bool forward) const {
        const auto junction=road.junctions[last];
        if (city.junctions()[junction].motorwayFork && road.rampDirection)
            forward=road.rampDirection<0;
        const auto carriageway=parkwayNodes[junction][forward];
        return carriageway==noNode?junction:carriageway;
    }

    Edge rampEdge(unsigned index,unsigned node,float start,float end) const {
        const auto& ramp=city.highway().sections()[index];
        const float metres=std::abs(start-end);
        const float speed=ramp.regionalLink()?25.8f:ramp.connector()?20.8f:ramp.entrance?16.7f:13.9f;
        return {node,{index,start,end,0.f,RouteSurface::Ramp},metres,metres/speed};
    }

    Edge streetEdge(unsigned index,float start,float end,bool crossing) const {
        const auto& road=city.streets()[index];
        const bool forward=end>=start;
        const auto node=road.junctions[forward];
        const auto& marks=city.roadMarkings(index,!forward);
        const auto& junction=city.junctions()[node];
        const float delay=crossing && junction.streets.size()>2u && !junction.motorwayFork
            ?(marks.signalled?6.5f:1.75f):0.f;
        const auto& time=streetTimes[index];
        const float metres=std::abs(end-start);
        return {streetNode(road,forward,forward),{index,start,end},metres,std::abs(time.at(end)-time.at(start))+delay};
    }

    std::vector<Edge> departure(RouteEndpoint endpoint,const std::optional<HighwayContact>& deck) const {
        std::vector<Edge> starts;
        if (!deck) {
            const auto from=endpoint.road;
            const auto& street=city.streets()[from.street];
            if (street.access!=CityStreet::AirportAccess::Public) return starts;
            for (const bool last:{false,true}) {
                const float station=last?street.length:0.f;
                if ((!endpoint.direction || last==(endpoint.direction>0)) && permits(street,from.along,station)) {
                    auto edge=streetEdge(from.street,from.along,station,std::abs(from.along-station)>.04f);
                    edge.node=streetNode(street,last,last);
                    starts.push_back(edge);
                }
            }
            return starts;
        }
        const auto index=deck->section;
        const auto& road=city.highway().sections()[index];
        if (!road.mainline() && !road.connector()) {
            const float finish=road.entrance?road.length():0.f;
            const unsigned node=road.entrance?rampMerges[index]:city.streets()[road.street].junctions[1];
            starts.push_back(rampEdge(index,node,deck->distance,finish));
            return starts;
        }
        const float side=road.connector()?-1.f:std::copysign(1.f,deck->offset);
        const auto distance=[&](Station stop) {
            return distanceAhead(road,{index,deck->distance,side},{index,stop.along,side});
        };
        const auto& stops=stations[index][side>0.f];
        const auto ahead=std::ranges::min_element(stops,{},distance);
        if (ahead!=stops.end() && std::isfinite(distance(*ahead))) {
            const float metres=distance(*ahead);
            if (road.connector()) starts.push_back(rampEdge(index,ahead->node,deck->distance,ahead->along));
            else starts.push_back({ahead->node,{index,deck->distance,ahead->along,side,RouteSurface::Mainline},
                metres,metres/mainlineSpeed(road)});
        }
        return starts;
    }
};

struct Arrival {
    unsigned previous=noNode;
    RoadLeg leg{};
    float metres=unreachable,cost=unreachable;
};

class Search {
    const Network& network_;
    std::optional<RouteEndpoint> origin_;
    std::optional<HighwayContact> deck_;
    const bool fastest_;
    std::vector<float> costs_,distances_;
    std::vector<Arrival> predecessors_;

public:
    Search(const Network& network,RouteEndpoint origin,const std::optional<HighwayContact>& deck,bool trace,bool fastest)
        : network_(network),origin_(deck?std::nullopt:std::optional{origin}),
          deck_(deck),fastest_(fastest),costs_(network.links.size(),unreachable),distances_(costs_.size(),unreachable),
          predecessors_(trace?network.links.size():0u) {
        using Candidate=std::pair<float,unsigned>;
        std::priority_queue<Candidate,std::vector<Candidate>,std::greater<>> queue;
        const auto visit=[&](const Edge& edge,unsigned from,float cost,float metres) {
            const float next=cost+weight(edge);
            if (next>=costs_[edge.node]) return;
            costs_[edge.node]=next;
            distances_[edge.node]=metres+edge.metres;
            if (trace) predecessors_[edge.node]={from,edge.leg,edge.metres,next};
            queue.emplace(next,edge.node);
        };
        for (const auto& edge:network.departure(origin,deck)) visit(edge,noNode,0.f,0.f);
        while (!queue.empty()) {
            const auto [cost,node]=queue.top();
            queue.pop();
            if (cost>costs_[node]) continue;
            for (const auto& edge:network.links[node]) visit(edge,node,cost,distances_[node]);
        }
    }

    Arrival onMotorway(MotorwayPoint pin) const {
        Arrival result;
        const auto& roads=network_.city.highway().sections();
        if (pin.section>=roads.size() || !std::isfinite(pin.station)) return result;
        const auto& road=roads[pin.section];
        const auto offer=[&](unsigned node,float start) {
            if (node!=noNode && !std::isfinite(costs_[node])) return;
            const float distance=distanceAhead(road,{pin.section,start,pin.side},pin);
            if (!std::isfinite(distance)) return;
            const auto leg=road.mainline()?Edge{0,{pin.section,start,pin.station,pin.side,RouteSurface::Mainline},
                    distance,distance/Network::mainlineSpeed(road)}:
                network_.rampEdge(pin.section,0,start,pin.station);
            const float cost=(node==noNode?0.f:costs_[node])+weight(leg);
            if (cost<result.cost) result={node,leg.leg,(node==noNode?0.f:distances_[node])+distance,cost};
        };
        if (deck_ && deck_->section==pin.section && (!road.mainline() || deck_->offset*pin.side>0.f))
            offer(noNode,deck_->distance);
        if (road.mainline() || road.connector()) {
            for (const auto& stop:network_.stations[pin.section][pin.side>0.f]) offer(stop.node,stop.along);
        } else if (road.entrance) offer(network_.city.streets()[road.street].junctions[1],0.f);
        else offer(network_.rampMerges[pin.section],road.length());
        return result;
    }

    Arrival arrival(RouteEndpoint endpoint) const {
        if (endpoint.motorway) return onMotorway(*endpoint.motorway);
        auto target=endpoint.road;
        const auto& roads=network_.city.streets();
        if (target.street>=roads.size() || !std::isfinite(target.along)) return {};
        const auto& road=roads[target.street];
        if (road.access!=CityStreet::AirportAccess::Public) return {};
        target.along=std::clamp(target.along,0.f,road.length);
        Arrival result;
        if (origin_ && origin_->road.street==target.street) {
            const float start=origin_->road.along,delta=target.along-start;
            const bool sameCarriageway=origin_->direction*endpoint.direction>=0;
            if (sameCarriageway && permits(road,start,target.along) &&
                delta*float(origin_->direction)>=0.f && delta*float(endpoint.direction)>=0.f) {
                const auto edge=network_.streetEdge(target.street,start,target.along,false);
                result={noNode,edge.leg,edge.metres,weight(edge)};
            }
        }
        for (const bool last:{false,true}) {
            const bool forward=!last;
            if (endpoint.direction && forward!=(endpoint.direction>0)) continue;
            const float station=last?road.length:0.f;
            const auto node=network_.streetNode(road,last,forward);
            const auto edge=network_.streetEdge(target.street,station,target.along,false);
            const float cost=costs_[node]+weight(edge);
            if (cost<result.cost && permits(road,station,target.along))
                result={node,edge.leg,distances_[node]+edge.metres,cost};
        }
        return result;
    }

    std::vector<RoadLeg> route(RouteEndpoint target) const {
        std::vector<RoadLeg> legs;
        auto stop=arrival(target);
        if (!std::isfinite(stop.metres)) return legs;
        if (std::abs(stop.leg.end-stop.leg.start)>.04f) legs.push_back(stop.leg);
        while (stop.previous!=noNode) {
            stop=predecessors_[stop.previous];
            if (stop.metres>.04f) legs.push_back(stop.leg);
        }
        std::ranges::reverse(legs);
        return legs;
    }

private:
    float weight(const Edge& edge) const { return fastest_?edge.seconds:edge.metres; }
};

const Network& routesFor(const CityLayout& city,std::optional<Network>& local) {
    if (&city==&cityLayout()) {
        static const Network network(city);
        return network;
    }
    return local.emplace(city);
}
} // namespace

std::vector<RoadLeg> shortestRoute(const CityLayout& city,RoadPoint from,RoadPoint to,
                                   const std::optional<HighwayContact>& deck) {
    std::optional<Network> local;
    return Search(routesFor(city,local),{from},deck,true,false).route({to});
}

std::vector<RoadLeg> fastestRoute(const CityLayout& city,RouteEndpoint from,RouteEndpoint to,
                                  const std::optional<HighwayContact>& deck) {
    std::optional<Network> local;
    return Search(routesFor(city,local),from,deck,true,true).route(to);
}

std::vector<float> fastestRouteDistances(const CityLayout& city,RouteEndpoint from,std::span<const RouteEndpoint> destinations,
                                         const std::optional<HighwayContact>& deck) {
    std::optional<Network> local;
    const Search routes(routesFor(city,local),from,deck,false,true);
    std::vector<float> results;
    results.reserve(destinations.size());
    for (const auto destination:destinations) results.push_back(routes.arrival(destination).metres);
    return results;
}

} // namespace relay::route_detail
