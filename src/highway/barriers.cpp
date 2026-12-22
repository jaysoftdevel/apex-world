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
    const float height=stepIndex==0u?barrierHeights[0]-joint.footingDrop:barrierHeights[stepIndex]*joint.heightScale;
    return joint.center+joint.across*(offset*barrierWidths[stepIndex])+V3{0,height,0};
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

void Highway::buildWalls() {
    // Trace the exposed perimeter of the united decks. Ramp and beltway cuts
    // meet at shared joints, even when they cross inside a road segment.
    constexpr float joinTolerance=.006f;
    constexpr auto missing=std::numeric_limits<std::size_t>::max();
    struct Node { V3 point; std::size_t before, after; bool placed; float footingDrop{},heightScale=1.f; };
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
    struct End { float footing{},height=1.f; };
    const auto connect=[&](V3 from,V3 to,End first=End{},End last=End{}) {
        if (rf::distance(from,to)<joinTolerance) return false;
        const auto left=joint(from),right=joint(to);
        if (left==right) return false;
        if (nodes[left].after!=missing || nodes[right].before!=missing)
            throw std::logic_error("Beltway wall perimeter branches at a road join");
        nodes[left].after=right;
        nodes[right].before=left;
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
            if (!atGradeStart) return End{};
            const float progress=smoothUnit(station/Highway::rampGroundBlendLength);
            return End{.18f*(1.f-progress),rf::mix(.22f,1.f,progress)};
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
            // The broad concrete foot leaves the full paved safety clearance inside the wall.
            path.joints.push_back({at.point+across*roadWallInset,across,at.footingDrop,at.heightScale});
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
