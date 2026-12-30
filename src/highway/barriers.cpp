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

namespace {
constexpr float roadWallHalfWidth=.14f;
constexpr float roadWallInset=Highway::barrierCenterOffset;
static_assert(Highway::rampHalfWidth-Highway::rampLaneWidth*.5f-roadWallInset-roadWallHalfWidth>=Highway::rampClearance);
constexpr std::array barrierHeights{-.034f,.071f,.344f,.805f,.83f};
constexpr std::array barrierWidths{1.f,1.f,.63f,.36f,.30f};

V3 wallPoint(const HighwayWall::Joint& joint,float offset,unsigned stepIndex) {
    // The lane-facing side (+across) runs vertically from the footing to
    // the crown. No collision posts, exposed W-beam edges or wheel ramps.
    const float width=offset>0.f?rf::mix(barrierWidths[stepIndex],1.f,joint.guard):barrierWidths[stepIndex];
    const float height=stepIndex==0u?barrierHeights[0]-joint.footingDrop:
        barrierHeights[stepIndex]*joint.heightScale*(1.f+.25f*joint.guard);
    return joint.center+joint.across*(offset*width)+V3{0,height,0};
}

HighwayWallFace wallFace(V3 a,V3 b,V3 c,V3 d) {
    return {{a,b,c,d},rf::normalized(rf::cross(b-a,c-a)+rf::cross(c-a,d-a))};
}
}

std::array<HighwayWallFace,9> HighwayWall::span(std::size_t from) const {
    const auto& a=joints[from];
    const auto& b=joints[from+1];
    std::array<HighwayWallFace,9> faces;
    unsigned index=0;
    for (const float side:{-halfWidth,halfWidth}) {
        const auto& first=side<0.f?a:b;
        const auto& last=side<0.f?b:a;
        for (unsigned n=1;n<barrierHeights.size();++n)
            faces[index++]=wallFace(wallPoint(first,side,n-1),wallPoint(last,side,n-1),
                wallPoint(last,side,n),wallPoint(first,side,n));
    }
    constexpr unsigned top=unsigned(barrierHeights.size())-1u;
    faces.back()=wallFace(wallPoint(a,-halfWidth,top),wallPoint(b,-halfWidth,top),
        wallPoint(b,halfWidth,top),wallPoint(a,halfWidth,top));
    return faces;
}

std::array<HighwayWallFace,4> HighwayWall::cap(bool start) const {
    const auto& at=start?joints.front():joints.back();
    const float side=start?halfWidth:-halfWidth;
    std::array<HighwayWallFace,4> faces;
    for (unsigned n=1;n<barrierHeights.size();++n)
        faces[n-1]=wallFace(wallPoint(at,side,n-1),wallPoint(at,-side,n-1),
            wallPoint(at,-side,n),wallPoint(at,side,n));
    return faces;
}

void Highway::buildWalls(const CityLayout& city) {
    // Trace the exposed perimeter of the united decks. Ramp and beltway cuts
    // meet at shared joints, even when they cross inside a road segment.
    constexpr float joinTolerance=.006f;
    constexpr auto missing=std::numeric_limits<std::size_t>::max();
    struct Node { V3 point; std::size_t before, after; bool placed; float footingDrop{},heightScale=1.f,guard{}; };
    std::vector<Node> nodes;
    std::map<std::pair<int,int>,std::vector<std::size_t>> buckets;
    const auto joint=[&](V3 p) {
        const int x=int(std::floor(p.x)),z=int(std::floor(p.z));
        for (int a=x-1;a<=x+1;++a) for (int b=z-1;b<=z+1;++b) {
            const auto found=buckets.find({a,b});
            if (found==buckets.end()) continue;
            for (auto index:found->second)
                if (rf::distance(nodes[index].point,p)<joinTolerance) return index;
        }
        buckets[{x,z}].push_back(nodes.size());
        nodes.push_back(Node{p,missing,missing,false});
        return nodes.size()-1;
    };
    wallRanges_.resize(sections_.size());
    struct End { float footing{},height=1.f,guard{}; };
    const auto connect=[&](V3 from,V3 to,End first=End{},End last=End{}) {
        if (rf::distance(from,to)<joinTolerance) return false;
        const auto left=joint(from),right=joint(to);
        if (left==right) return false;
        if (nodes[left].after!=missing || nodes[right].before!=missing)
            throw std::logic_error("Beltway wall perimeter branches at a road join");
        nodes[left].after=right;
        nodes[right].before=left;
        nodes[left].guard=std::max(nodes[left].guard,first.guard);
        nodes[right].guard=std::max(nodes[right].guard,last.guard);
        nodes[left].footingDrop=std::max(nodes[left].footingDrop,first.footing);
        nodes[right].footingDrop=std::max(nodes[right].footingDrop,last.footing);
        nodes[left].heightScale=std::min(nodes[left].heightScale,first.height);
        nodes[right].heightScale=std::min(nodes[right].heightScale,last.height);
        return true;
    };
    for (unsigned index=0;index<sections_.size();++index) {
        const auto& road=sections_[index];
        const bool atGradeStart=!road.mainline() && !road.connector();
        const auto transition=[&](float station) {
            // The pavement blends into surveyed city terrain at the ramp foot.
            const float progress=atGradeStart?smoothUnit(station/Highway::rampGroundBlendLength):1.f;
            End result{.18f*(1.f-progress),rf::mix(.22f,1.f,progress)};
            if (road.stadiumBranch()) {
                // Both sides of a merge use the same welded perimeter. Slip
                // stationing ends inside the bore, so only ease at its mouth.
                const float d=road.connector()?std::min(station-road.portalStart,road.portalEnd-station):
                    station-road.portalStart;
                result.guard=smoothUnit((d+80.f)/40.f);
            }
            return result;
        };
        for (std::size_t i=1;i<road.stations.size();++i) {
            const auto& a=road.stations[i-1];
            const auto& b=road.stations[i];
            for (const float side:{-1.f,1.f}) {
                const auto start=a.at(road.edge(a,side));
                const auto end=b.at(road.edge(b,side));
                for (const auto& [lo,hi]:exposedEdge(index,unsigned(i-1),start,end)) {
                    const auto from=rf::mix(start,end,lo),to=rf::mix(start,end,hi);
                    const float first=rf::mix(a.distance,b.distance,lo),last=rf::mix(a.distance,b.distance,hi);
                    const auto startEnd=transition(first),finishEnd=transition(last);
                    if (!(side<0.f?connect(from,to,startEnd,finishEnd):connect(to,from,finishEnd,startEnd))) continue;
                    wallRanges_[index][side>0.f].emplace_back(first,last);
                }
            }
        }
        // A ground ramp meets its feeder street across the full paved mouth.
        // Transverse walls belong to the exposed ends of motorway decks.
        if (road.mainline() && !road.ring()) {
            for (const bool start:{true,false}) {
                const auto& end=start?road.stations.front():road.stations.back();
                const float side=start?1.f:-1.f;
                const auto from=end.at(road.edge(end,side)),to=end.at(road.edge(end,-side));
                const auto span=start?0u:unsigned(road.stations.size()-2u);
                for (const auto& [lo,hi]:exposedEdge(index,span,from,to))
                    connect(rf::mix(from,to,lo),rf::mix(from,to,hi));
            }
        }
    }
    const auto walk=[&](std::size_t start) {
        HighwayWall path{{},roadWallHalfWidth};
        auto here=start;
        while (here!=missing && !nodes[here].placed) {
            auto& at=nodes[here];
            const auto before=at.before==missing?at.point:nodes[at.before].point;
            const auto after=at.after==missing?at.point:nodes[at.after].point;
            const auto incoming=at.before==missing?rightOf(after-at.point):rightOf(at.point-before);
            const auto outgoing=at.after==missing?incoming:rightOf(after-at.point);
            const auto bisector=rf::normalized(incoming+outgoing);
            const auto across=bisector/std::max(.36f,rf::dot(bisector,outgoing));
            if (at.guard==1.f && rf::dot(incoming,outgoing)<-.70f) {
                // A miter at a fork produces a collision spear. Turn the
                // continuous rail around the end of the dividing wall. Hold
                // its lane-facing radius and narrow the back of the casting
                // so the inside of the arc cannot fold over itself.
                constexpr float scale=.68f;
                constexpr float radius=roadWallInset+roadWallHalfWidth*(1.f-scale);
                const float sweep=std::atan2(rf::cross(incoming,outgoing).y,rf::dot(incoming,outgoing));
                const auto steps=unsigned(std::ceil(std::abs(sweep)/.16f));
                for (unsigned j=0;j<=steps;++j) {
                    const float t=sweep*float(j)/float(steps);
                    const auto normal=incoming*std::cos(t)+rightOf(incoming)*std::sin(t);
                    path.joints.push_back({at.point+normal*radius,normal*scale,at.footingDrop,at.heightScale,at.guard});
                }
            } else {
                // A short sliver at the edge of a welded slip can leave a
                // kink. Blend the rail toward its chord, never the lane.
                auto center=at.point;
                if (at.guard==1.f && at.before!=missing && at.after!=missing) {
                    const float a=rf::flatDistance(before,at.point),b=rf::flatDistance(at.point,after);
                    if (std::min(a,b)<.85f && a+b>.01f) {
                        auto delta=rf::mix(before,after,a/(a+b))-at.point;
                        delta.y=0.f;
                        center+=delta*std::min(.53f,.09f/std::max(.001f,rf::length(delta)));
                    }
                }
                path.joints.push_back({center+across*roadWallInset,across,at.footingDrop,at.heightScale,at.guard});
            }
            at.placed=true;
            here=at.after;
        }
        if (here==start) {
            path.closed=true;
            path.joints.push_back(path.joints.front());
        }
        walls_.push_back(std::move(path));
    };
    for (std::size_t i=0;i<nodes.size();++i)
        if (nodes[i].before==missing) walk(i);
    for (std::size_t i=0;i<nodes.size();++i)
        if (!nodes[i].placed) walk(i);

    // The street cuts used one box per wall panel. Put a single welded
    // collision ribbon in front of those joints, following the local road
    // frame. Ease both ends below the verge before the junctions.
    for (const auto& street:city.streets()) if (street.tunnel) {
        constexpr float start=12.f;
        const float run=street.length-2.f*start;
        if (run<=0.f) continue;
        const auto count=unsigned(std::ceil(run/2.5f));
        for (const float side:{-1.f,1.f}) {
            HighwayWall path{{},roadWallHalfWidth};
            path.joints.reserve(count+1u);
            for (unsigned j=0;j<=count;++j) {
                const float d=run*float(j)/float(count);
                const float at=side>0.f?start+d:street.length-start-d;
                const float fade=smoothUnit(std::min(d,run-d)/7.f);
                auto center=street.at(at,side*(street.halfWidth+.39f+.55f*(1.f-fade)));
                center.y=city.streetElevation(street,at,0.f)-.22f*(1.f-fade);
                path.joints.push_back({center,street.lateral(at)*(-side),.08f,.05f+.95f*fade,1.f});
            }
            walls_.push_back(std::move(path));
        }
    }

    medianOpenings_.clear();
    constexpr float halfOpening=12.f;
    constexpr float accessClearance=60.f;
    for (unsigned index=0;index<sections_.size();++index) {
        const auto& road=sections_[index];
        if (!road.mainline()) continue;
        const auto firstOpening=medianOpenings_.size();
        const auto suitable=[&](float distance) {
            if (distance<120.f || distance>road.length()-120.f) return false;
            const auto entrance=road.at(distance-halfOpening),exit=road.at(distance+halfOpening);
            if (std::abs(entrance.center.y-exit.center.y)>.60f || rf::dot(entrance.right,exit.right)<.992f)
                return false;
            const auto closeToAccess=[&](float station,float start,float end) {
                const float along=relativeStation(road,distance,station);
                return along>start-accessClearance && along<end+accessClearance;
            };
            return std::ranges::none_of(sections_,[&](const HighwaySection& branch) {
                return !branch.mainline() && ((branch.mergeHighway==index &&
                    closeToAccess(branch.mergeDistance,branch.mergeGapStart,branch.mergeGapEnd)) ||
                    (branch.sourceHighway==index &&
                        closeToAccess(branch.sourceMergeDistance,branch.sourceGapStart,branch.sourceGapEnd)));
            });
        };
        const auto count=std::max(2u,unsigned(road.length()/1500.f));
        const float spacing=road.length()/float(count);
        for (unsigned slot=0;slot<count;++slot) {
            const float target=(float(slot)+.5f)*spacing;
            const auto open=[&](float center) {
                if (!suitable(center)) return false;
                medianOpenings_.push_back({index,center-halfOpening,center+halfOpening});
                return true;
            };
            if (open(target)) continue;
            for (float move=10.f;move<spacing*.47f;move+=10.f)
                if (open(target+move) || open(target-move)) break;
        }

        const auto appendSpan=[&](HighwayWall& median,float from,float to,bool includeStart) {
            const auto append=[&](const HighwayStation& station) {
                median.joints.push_back({station.center,station.right});
            };
            if (includeStart) append(road.at(from));
            const auto start=std::ranges::upper_bound(road.stations,from+.001f,{},&HighwayStation::distance);
            for (auto next=start;next!=road.stations.end() && next->distance<to-.001f;++next) append(*next);
            append(road.at(to));
        };
        const auto gaps=std::span(medianOpenings_).subspan(firstOpening);
        if (gaps.empty()) {
            HighwayWall median{{},medianHalfWidth,road.ring()};
            for (const auto& station:road.stations) median.joints.push_back({station.center,station.right});
            walls_.push_back(std::move(median));
            continue;
        }
        if (!road.ring()) {
            HighwayWall first{{},medianHalfWidth};
            appendSpan(first,0.f,gaps.front().start,true);
            walls_.push_back(std::move(first));
        }
        for (std::size_t gap=0;gap<gaps.size();++gap) {
            HighwayWall median{{},medianHalfWidth};
            const bool last=gap+1u==gaps.size();
            appendSpan(median,gaps[gap].end,last?road.length():gaps[gap+1u].start,true);
            if (last && road.ring()) appendSpan(median,0.f,gaps.front().start,false);
            walls_.push_back(std::move(median));
        }
    }
}

} // namespace relay
