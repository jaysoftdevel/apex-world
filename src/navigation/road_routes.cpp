#include "road_routes.hpp"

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
    return (end-start)*float(road.rampDirection)>=-.01f;
}

struct Edge {
    unsigned node;
    RoadLeg leg;
    float metres;
};

struct Network {
    struct Station { float along; unsigned node; };
    const CityLayout& city;
    std::vector<std::vector<Edge>> links;
    std::vector<std::array<std::vector<Station>,2>> stations;
    std::vector<unsigned> rampMerges;

    explicit Network(const CityLayout& layout) : city(layout),links(city.junctions().size()),
        stations(city.highway().sections().size()),rampMerges(stations.size(),noNode) {
        const auto& roads=city.streets();
        const auto& sections=city.highway().sections();
        for (unsigned index=0;index<roads.size();++index) {
            const auto& road=roads[index];
            for (const bool forward:{true,false}) {
                const float start=forward?0.f:road.length,end=forward?road.length:0.f;
                if (permits(road,start,end))
                    links[road.junctions[!forward]].push_back({road.junctions[forward],{index,start,end},road.length});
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
            if (ramp.entrance)
                links[access].push_back({merge,{index,0.f,length,0.f,RouteSurface::Ramp},length});
            else links[merge].push_back({access,{index,length,0.f,0.f,RouteSurface::Ramp},length});
        }
        for (unsigned index=0;index<sections.size();++index) for (const float side:{-1.f,1.f}) {
            auto& stops=stations[index][side>0.f];
            if (stops.size()<2) continue;
            const float direction=Highway::travelSign(side);
            std::ranges::sort(stops,[=](Station a,Station b) {return direction*a.along<direction*b.along;});
            const auto add=[&](Station a,Station b) {
                const float metres=distanceAhead(sections[index],{index,a.along,side},{index,b.along,side});
                links[a.node].push_back({b.node,{index,a.along,b.along,side,RouteSurface::Mainline},metres});
            };
            for (std::size_t n=1;n<stops.size();++n) add(stops[n-1],stops[n]);
            if (sections[index].ring()) add(stops.back(),stops.front());
        }
    }

    std::vector<Edge> departure(RoadPoint from,const std::optional<HighwayContact>& deck) const {
        std::vector<Edge> starts;
        if (!deck) {
            const auto& street=city.streets()[from.street];
            for (const bool last:{false,true}) {
                const float station=last?street.length:0.f;
                if (permits(street,from.along,station))
                    starts.push_back({street.junctions[last],{from.street,from.along,station},std::abs(from.along-station)});
            }
            return starts;
        }
        const auto index=deck->section;
        const auto& road=city.highway().sections()[index];
        if (!road.mainline()) {
            const float finish=road.entrance?road.length():0.f;
            const unsigned node=road.entrance?rampMerges[index]:city.streets()[road.street].junctions[1];
            starts.push_back({node,{index,deck->distance,finish,0.f,RouteSurface::Ramp},std::abs(finish-deck->distance)});
            return starts;
        }
        const float side=std::copysign(1.f,deck->offset);
        const auto distance=[&](Station stop) {
            return distanceAhead(road,{index,deck->distance,side},{index,stop.along,side});
        };
        const auto& stops=stations[index][side>0.f];
        const auto ahead=std::ranges::min_element(stops,{},distance);
        if (ahead!=stops.end() && std::isfinite(distance(*ahead)))
            starts.push_back({ahead->node,{index,deck->distance,ahead->along,side,RouteSurface::Mainline},distance(*ahead)});
        return starts;
    }
};

struct Arrival {
    unsigned previous=noNode;
    RoadLeg leg{};
    float metres=unreachable;
};

class Search {
    const Network& network_;
    std::optional<RoadPoint> origin_;
    std::vector<float> distances_;
    std::vector<Arrival> predecessors_;

public:
    Search(const Network& network,RoadPoint origin,const std::optional<HighwayContact>& deck,bool trace)
        : network_(network),origin_(deck?std::nullopt:std::optional{origin}),
          distances_(network.links.size(),unreachable),predecessors_(trace?network.links.size():0u) {
        using Candidate=std::pair<float,unsigned>;
        std::priority_queue<Candidate,std::vector<Candidate>,std::greater<>> queue;
        const auto visit=[&](const Edge& edge,unsigned from,float distance) {
            const float next=distance+edge.metres;
            if (next>=distances_[edge.node]) return;
            distances_[edge.node]=next;
            if (trace) predecessors_[edge.node]={from,edge.leg,edge.metres};
            queue.emplace(next,edge.node);
        };
        for (const auto& edge:network.departure(origin,deck)) visit(edge,noNode,0.f);
        while (!queue.empty()) {
            const auto [distance,node]=queue.top();
            queue.pop();
            if (distance>distances_[node]) continue;
            for (const auto& edge:network.links[node]) visit(edge,node,distance);
        }
    }

    Arrival arrival(RoadPoint target) const {
        const auto& roads=network_.city.streets();
        if (target.street>=roads.size() || !std::isfinite(target.along)) return {};
        const auto& road=roads[target.street];
        target.along=std::clamp(target.along,0.f,road.length);
        Arrival result;
        if (origin_ && origin_->street==target.street && permits(road,origin_->along,target.along))
            result={noNode,{target.street,origin_->along,target.along},std::abs(target.along-origin_->along)};
        for (const bool last:{false,true}) {
            const float station=last?road.length:0.f;
            const auto node=road.junctions[last];
            const float distance=distances_[node]+std::abs(target.along-station);
            if (distance<result.metres && permits(road,station,target.along))
                result={node,{target.street,station,target.along},distance};
        }
        return result;
    }

    std::vector<RoadLeg> route(RoadPoint target) const {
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
    return Search(routesFor(city,local),from,deck,true).route(to);
}

std::vector<float> shortestDistances(const CityLayout& city,RoadPoint from,std::span<const RoadPoint> destinations,
                                     const std::optional<HighwayContact>& deck) {
    std::optional<Network> local;
    const Search routes(routesFor(city,local),from,deck,false);
    std::vector<float> results;
    results.reserve(destinations.size());
    for (const auto destination:destinations) results.push_back(routes.arrival(destination).metres);
    return results;
}

} // namespace relay::route_detail
