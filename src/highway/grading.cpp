#include <algorithm>
#include <iterator>
#include "highway.hpp"
#include "city_layout.hpp"
#include "city_survey.hpp"
#ifndef APEX_RELAY_SURVEY_ROAD_GRADES
#include "highway_levels.hpp"
#endif

#include <cmath>
#include <limits>
#include <queue>
#include <stdexcept>
#include <string>
#include "highway/geometry_detail.hpp"

namespace relay {

using namespace highway_detail;

void Highway::gradeSections(const CityLayout& city,const std::vector<Joins>& joins) {
    struct Link { std::size_t next; float rise; };
    struct Level {
        float height{};
        std::vector<Link> links;
    };
    std::vector<std::size_t> first;
    std::vector<Level> levels;
    for (const auto& road:sections_) {
        first.push_back(levels.size());
        levels.resize(levels.size()+road.stations.size());
    }
    std::vector<std::vector<float>> levelEnds(sections_.size());
    const auto markFlat=[&](unsigned trunk,const std::vector<unsigned>& stations) {
        const auto& road=sections_[trunk];
        for (const auto station:stations) levelEnds[trunk].push_back(road.stations[station].distance);
    };
    for (unsigned index=0;index<sections_.size();++index) {
        const auto& road=sections_[index];
        if (road.mainline()) continue;
        const auto& join=joins[index];
        // The Moorberry approaches follow the existing mountain grade.
        // Flattening two wide merge zones here would create steep crests.
        if (road.interchange==61u) continue;
        markFlat(road.mergeHighway,join.merge);
        levelEnds[index].push_back(road.stations[road.levelStart].distance);
        if (road.connector()) {
            markFlat(road.sourceHighway,join.source);
            levelEnds[index].push_back(road.stations[road.sourceLevelEnd].distance);
        }
    }
    for (auto& stations:levelEnds) std::ranges::sort(stations);
    const auto connect=[&](std::size_t a,std::size_t b,float rise) {
        levels[a].links.push_back({b,rise});
        levels[b].links.push_back({a,rise});
    };
    const auto& ring=sections_.front();
    connect(0,ring.stations.size()-1u,0.f);
    for (std::size_t section=0;section<sections_.size();++section) {
        const auto& road=sections_[section];
        const auto& stations=road.stations;
        const auto origin=first[section];
        const auto* approach=road.mainline() || road.connector()?nullptr:&city.streets()[road.street];
        const auto* terminal=approach?&city.junctions()[approach->junctions[1]]:nullptr;
        const auto required=[&](const HighwayStation& station) {
            const float left=road.edge(station,-1.f),right=road.edge(station,1.f);
            const unsigned steps=unsigned(std::ceil((right-left)/1.20f));
            float minimum=-std::numeric_limits<float>::infinity();
            for (unsigned j=0;j<=steps;++j) {
                const V3 p=station.at(rf::mix(left,right,float(j)/float(steps)));
                const auto below=city.paving(p.x,p.z);
                const bool feeder=approach && (below.street==approach || below.junction==terminal);
                const bool crossing=!feeder && (below.road<.62f || below.verge<.22f || below.driveway);
                const float above=approach?.066f*smoothUnit(station.distance/9.f):.066f;
                const float surface=below.elevation+(crossing?streetClearance+deckThickness+.15f:above);
                minimum=std::max(minimum,surface);
                if (city.waterDistance(p.x,p.z)<.55f)
                    minimum=std::max(minimum,CityLayout::waterLevel+waterClearance+deckThickness);
            }
            return minimum;
        };
        for (std::size_t i=0;i<stations.size();++i)
            levels[origin+i].height=required(stations[i]);
        if (approach) {
            const auto start=stations.front().center;
            levels[origin].height=city.elevation(start.x,start.z)+.028f;
        }
        for (std::size_t i=1;i<stations.size();++i) {
            const auto& a=stations[i-1];
            const auto& b=stations[i];
            const float middle=(a.distance+b.distance)*.5f;
            const float run=b.distance-a.distance;
            const float sample=required(road.at(middle));
            // Both ends must support the clearance at the centre of a deck triangle.
            if (i>1u || !approach) levels[origin+i-1].height=std::max(levels[origin+i-1].height,sample);
            levels[origin+i].height=std::max(levels[origin+i].height,sample);
            float grade=.044f;
            if (!road.mainline()) {
                const float end=std::max(0.f,stations[road.levelStart].distance-middle);
                const float fromApproach=rf::mix(.074f,.094f,smoothUnit(middle/19.f));
                const float toJunction=rf::mix(.034f,.094f,smoothUnit(end/22.f));
                grade=road.interchange==61u?fromApproach:std::min(fromApproach,toJunction);
                if (approach) grade=std::min(grade,.026f+.0033f*middle);
            }
            const auto& anchors=levelEnds[section];
            if (!anchors.empty()) {
                const auto near=std::ranges::lower_bound(anchors,middle);
                const float after=near==anchors.end()?(road.ring()?anchors.front()+road.length():1.e6f):*near;
                const float before=near==anchors.begin()?(road.ring()?anchors.back()-road.length():-1.e6f):*std::prev(near);
                const float fromLevel=std::min(after-middle,middle-before);
                const float curvature=road.mainline()?.00165f:.0033f;
                grade=std::min(grade,curvature*fromLevel);
            }
            connect(origin+i-1,origin+i,run*grade);
        }
        const auto weld=[&](unsigned trunk,const std::vector<unsigned>& joined,std::size_t begin,std::size_t end) {
            const auto join=first[trunk]+joined.front();
            for (const auto station:std::span(joined).subspan(1u)) connect(join,first[trunk]+station,0.f);
            for (auto i=begin;i<=end;++i) connect(join,origin+i,0.f);
        };
        if (!road.mainline()) {
            if (road.interchange!=61u) weld(road.mergeHighway,joins[section].merge,road.levelStart,stations.size()-1u);
            if (road.connector()) weld(road.sourceHighway,joins[section].source,0u,road.sourceLevelEnd);
        }
    }
    // At crossings, transmit the lower deck elevation to the upper deck with an
    // added clearance. Ramp mouths have separate zero-rise links for a flush join.
    for (unsigned upper=1;upper<sections_.size();++upper) {
        const auto& road=sections_[upper];
        for (unsigned i=0;i+1u<road.stations.size();++i) {
            const auto face=footprint(road,i);
            const auto [lo,hi]=bounds(face);
            for (const auto other:nearby(lo,hi)) {
                if (other.road>=upper) break;
                if (sharesDeck(upper,i,other.road) || sharesDeck(other.road,other.from,upper)) continue;
                const auto& crossed=sections_[other.road];
                if (!jsd::footprintsOverlap(face,footprint(crossed,other.from))) continue;
                const bool adjacentMouths=(!crossed.mainline() && !road.mainline()) &&
                    ((other.from>=crossed.levelStart && sharesDeck(upper,i,crossed.mergeHighway)) ||
                    (crossed.connector() && other.from<crossed.sourceLevelEnd && sharesDeck(upper,i,crossed.sourceHighway)));
                if (adjacentMouths) continue;
                auto from=first[other.road]+other.from,to=first[upper]+i;
                // The inside directional bridges can pass beneath the higher
                // outside arcs while clearing the through decks. Their IDs
                // stay in route order for traffic and saved event routes.
                // The M1/M4 through lanes run below the beltway. Keep
                // the four turn spans in two pairs, so a change of motorway
                // numbering cannot invert the decks at Southgate.
                const bool through=road.sourceTerminal && road.mergeTerminal;
                const auto south=[](const HighwaySection& r) {
                    return r.interchange==7u || r.interchange==40u;
                };
                if (through || (south(road) && south(crossed) && crossed.directionalFlyover &&
                                !road.directionalFlyover) ||
                    (road.directionalFlyover && crossed.connector() &&
                     road.interchange==crossed.interchange && !crossed.directionalFlyover &&
                     (!south(road) || road.sourceHighway==crossed.sourceHighway)))
                    std::swap(from,to);
                constexpr float separation=streetClearance+deckThickness+.20f;
                for (auto n:{from,from+1u}) for (auto m:{to,to+1u})
                    levels[n].links.push_back({m,-separation});
            }
        }
    }
    // Propagate road, water and terrain clearances only as far as the road grade requires.
    // A zero-rise link forces the shared part of a ramp and beltway to the same elevation.
    [[maybe_unused]] const auto fit=[&] {
        using Candidate=std::pair<float,std::size_t>;
        std::priority_queue<Candidate> pending;
        for (std::size_t i=0;i<levels.size();++i) pending.push({levels[i].height,i});
        while (!pending.empty()) {
            const auto [height,at]=pending.top();
            pending.pop();
            const auto& level=levels[at];
            if (height<level.height) continue;
            for (const auto [next,rise]:level.links) {
                const float minimum=height-rise;
                if (levels[next].height>=minimum) continue;
                if (minimum>350.f) throw std::logic_error("Conflicting motorway deck clearance requirements");
                levels[next].height=minimum;
                pending.push({minimum,next});
            }
        }
    };
#ifndef APEX_RELAY_SURVEY_ROAD_GRADES
    // The survey profiles solve clearance, grade and vertical curves together.
    // Validate them against the exact runtime geometry before using them.
    constexpr float tolerance=.008f;
    if (highway_design::profiles.size()!=sections_.size() || highway_design::heights.size()!=levels.size())
        throw std::logic_error("Motorway elevation profiles do not match the road plan");
    const auto elevation=[](std::size_t index) {
        return float(highway_design::heights[index])*.0001f;
    };
    for (std::size_t section=0;section<sections_.size();++section) {
        const auto& road=sections_[section];
        const auto& profile=highway_design::profiles[section];
        const auto& start=road.stations.front().center;
        const auto& finish=road.stations.back().center;
        if (profile.count!=road.stations.size() || std::abs(profile.length-road.length())>.10f ||
            rf::flatDistance(start,{profile.startX,0.f,profile.startZ})>.015f ||
            rf::flatDistance(finish,{profile.endX,0.f,profile.endZ})>.015f)
            throw std::logic_error(std::string(road.name)+" has a mismatched elevation profile");
        if (!road.mainline() && !road.connector() && elevation(first[section])-levels[first[section]].height>.08f)
            throw std::logic_error(std::string(road.name)+" has a raised ground approach");
        for (std::size_t i=0;i<road.stations.size();++i) {
            const auto index=first[section]+i;
            const float height=elevation(index);
            auto& level=levels[index];
            if (height<level.height-tolerance)
                throw std::logic_error(std::string(road.name)+" elevation profile clips the ground");
            for (const auto [next,rise]:level.links)
                if (height>elevation(next)+rise+tolerance)
                    throw std::logic_error(std::string(road.name)+" elevation profile violates deck clearance or grade");
            level.height=height;
        }
    }
#else
    fit();
#endif
    for (std::size_t section=0;section<sections_.size();++section) {
        auto& road=sections_[section];
        auto& stations=road.stations;
        const auto origin=first[section];
        const bool atGrade=!road.mainline() && !road.connector();
        float approachOffset=0.f,crossfall=0.f,transition=1.f;
        if (atGrade) {
            const auto& mouth=stations.front();
            const auto left=mouth.at(-road.halfWidth),right=mouth.at(road.halfWidth);
            const float leftGround=city.elevation(left.x,left.z),rightGround=city.elevation(right.x,right.z);
            const float centerGround=city.elevation(mouth.center.x,mouth.center.z);
            const float throat=std::max(centerGround,(leftGround+rightGround)*.5f)+.012f;
            approachOffset=throat-levels[origin].height;
            crossfall=rf::clamp((rightGround-leftGround)/(2.f*road.halfWidth),-.035f,.035f);
            transition=std::min(68.f,stations[road.levelStart].distance);
        }
        for (std::size_t i=0;i<stations.size();++i) {
            auto& at=stations[i];
            at.center.y=levels[origin+i].height;
            if (!atGrade || at.distance>=transition) continue;
            // Fade only the join offset. Re-sampling the terrain along the ramp
            // would introduce its dips into the surveyed motorway profile.
            const float t=at.distance/transition;
            const float fade=1.f-t*t*t*(t*(6.f*t-15.f)+10.f);
            at.center.y+=approachOffset*fade;
            at.crossfall=crossfall*(1.f-smoothUnit(at.distance/rampGroundBlendLength));
        }
        if (road.interchange==61u) {
            // A sloping host also imposes a transverse grade on the
            // diverging lane. Match the deck at both pavement edges.
            const auto& host=sections_[road.mergeHighway];
            const auto height=[&](V3 p) {
                float station=road.mergeDistance;
                for (int step=0;step<5;++step) {
                    const auto at=host.at(station);
                    station+=rf::dot(p-at.center,rf::cross(at.right,V3{0,1,0}));
                }
                return host.at(station).center.y;
            };
            for (auto i=road.levelStart;i<stations.size();++i) {
                auto& at=stations[i];
                const auto l=height(at.at(-road.halfWidth)),r=height(at.at(road.halfWidth));
                if (std::abs(height(at.center)-at.center.y)>.025f)
                    throw std::logic_error("Moorberry ramp grade mismatch");
                at.center.y=(l+r)*.5f;
                at.crossfall=(r-l)/(2.f*road.halfWidth);
            }
        }
        for (std::size_t i=0;i<stations.size();++i) {
            const auto before=i?i-1:road.ring()?stations.size()-2u:0u;
            const auto after=i+1<stations.size()?i+1:road.ring()?1u:i;
            const auto tangent=stations[after].center-stations[before].center;
            const auto side=stations[i].right+V3{0.f,stations[i].crossfall,0.f};
            stations[i].normal=rf::normalized(rf::cross(tangent,side));
        }
        if (road.ring()) stations.back().normal=stations.front().normal;
    }
}

} // namespace relay
