#pragma once

#include "track.hpp"
#include <jsd/surface_clip.hpp>

#include <algorithm>
#include <map>
#include <span>

namespace relay {
class CityLayout;

struct HighwayStation {
    V3 center, right, normal{0,1,0};
    float distance{};
    std::array<float,2> auxiliaryWidth{};
    float crossfall{};
    V3 at(float offset) const { return center+right*offset+V3{0.f,crossfall*offset,0.f}; }
    float auxiliary(float side) const { return auxiliaryWidth[side>0.f]; }
};

struct HighwaySection {
    static constexpr unsigned noHighway=~0u;
    std::string_view name;
    std::vector<HighwayStation> stations;
    float halfWidth{};
    float mergeDistance{};
    float mergeSide{};
    unsigned street{};
    float approach{};
    bool entrance{};
    unsigned levelStart{};
    float mergeGapStart{}, mergeGapEnd{};
    unsigned interchange{};
    bool closed{};
    unsigned mergeHighway{},sourceHighway=noHighway;
    float sourceMergeDistance{},sourceMergeSide{};
    float sourceGapStart{},sourceGapEnd{};
    unsigned sourceLevelEnd{};
    bool sourceTerminal{},mergeTerminal{},directionalFlyover{};
    bool mainline() const { return mergeSide==0.f; }
    bool ring() const { return mainline() && closed; }
    bool connector() const { return sourceHighway!=noHighway; }
    // A motorway link has both ends. Only its source is a departure.
    float portalStart{},portalEnd{};
    bool stadiumBranch() const { return interchange==70u || interchange==71u; }
    bool covered(float d) const { return stadiumBranch() && d>=portalStart && d<=portalEnd; }
    bool regionalLink() const { return connector() && ((interchange>=56u && interchange<=59u) || stadiumBranch()); }
    bool hasDeparture() const { return !mainline() && (!entrance || connector()); }
    bool entryRamp() const { return !mainline() && entrance && !connector(); }
    unsigned lanes() const;
    float laneHalfWidth() const;
    // One-way links have no central reservation. Distances are measured
    // from the link centreline, with the rightmost through lane at -X.
    float outerLinkLane() const;
    float linkAuxiliaryCenter() const;
    float nearestLinkLane(float offset) const;
    float length() const { return stations.back().distance; }
    float station(float distance) const;
    float edge(const HighwayStation& station,float side) const;
    HighwayStation at(float distance) const;
    HighwayStation atRouteDistance(float distance) const { return at(station(distance)); }
};

struct MotorwayPoint { unsigned section; float station,side; };

struct HighwayContact {
    float height, distance, offset;
    V3 direction, right, normal;
    unsigned section;
};

struct HighwayWallFace {
    std::array<V3,4> corners;
    V3 normal;
};

struct HighwayWall {
    struct Joint {
        V3 center, across;
        float footingDrop{};
        float heightScale=1.f;
        float guard{}; // smooth transition from cast parapet to tunnel rail
    };
    std::vector<Joint> joints;
    float halfWidth{};
    bool closed{};
    std::array<HighwayWallFace,9> span(std::size_t from) const;
    std::array<HighwayWallFace,4> cap(bool start) const;
};

struct HighwayMedianOpening {
    static constexpr unsigned coneCount=7u;
    unsigned section;
    float start,end;
    float coneStation(unsigned index) const {
        return rf::mix(start,end,(float(index)+.5f)/float(coneCount));
    }
};

struct HighwaySupport {
    struct Foot {
        V3 ground;
        bool inWater{};
        float foundationDepth{};
    };
    unsigned section{};
    float distance{},capHalfWidth{},capDepth{},capHeight{},columnWidth{};
    std::array<Foot,2> feet{};
    unsigned footCount{};
    static constexpr float bearingHeight=.13f;
    static constexpr float footingOverhang=.38f;
};

struct HighwayBridgeSpan {
    unsigned section{};
    // Beltway structures can wrap into the next lap to keep a span continuous.
    float start{},end{};
    float underDeckDepth{},trussHeight{};
    float trussStart{},trussEnd{};
};

struct HighwayBridgePlan {
    std::vector<HighwaySupport> supports;
    std::vector<HighwayBridgeSpan> spans;
};

class Highway {
public:
    static constexpr std::string_view name="Glassport Beltway";
    static constexpr unsigned lanesPerDirection=3;
    static constexpr float laneWidth=4.f;
    static constexpr float medianHalfWidth=.34f;
    static constexpr float innerShoulderWidth=2.10f;
    static constexpr float outerShoulderWidth=3.35f;
    static constexpr float innerLaneEdge=medianHalfWidth+innerShoulderWidth;
    static constexpr float outerLaneEdge=innerLaneEdge+lanesPerDirection*laneWidth;
    static constexpr float ringHalfWidth=outerLaneEdge+outerShoulderWidth;
    static constexpr float auxiliaryLaneWidth=4.f;
    static constexpr float auxiliaryLength=550.f;
    static constexpr float mergeTaper=120.f;
    static constexpr float mouthBlendLength=20.f;
    static constexpr float accelerationLength(unsigned mainline) { return mainline==0u?auxiliaryLength:140.f; }
    static constexpr float taperLength(unsigned mainline) { return mainline==0u?mergeTaper:72.f; }
    static constexpr float rampClearance=2.f;
    static constexpr float auxiliaryBufferWidth=2.10f;
    static constexpr float auxiliaryLaneCenter=outerLaneEdge+auxiliaryBufferWidth+auxiliaryLaneWidth*.5f;
    static constexpr float rampLaneWidth=3.65f;
    static constexpr float rampHalfWidth=rampLaneWidth*.5f+rampClearance+.225f;
    static constexpr float rampGroundBlendLength=8.f;
    static constexpr float barrierCenterOffset=.075f;
    // The usual one-way link has two lanes. M45 carries three between
    // the M40 and M5 collectors. Keep the same shoulder on either side.
    static constexpr unsigned stadiumLanes=3u;
    static constexpr float stadiumHalfWidth=stadiumLanes*rampLaneWidth*.5f+rampClearance+.225f;
    static constexpr float stadiumLaneCenter=auxiliaryLaneCenter+(stadiumLanes-1u)*auxiliaryLaneWidth*.5f;
    static constexpr float linkAuxiliaryCenter=rampLaneWidth+auxiliaryBufferWidth+auxiliaryLaneWidth*.5f;
    static constexpr float connectorHalfWidth=rampLaneWidth+rampClearance+.225f;
    static constexpr float connectorLaneCenter=auxiliaryLaneCenter+auxiliaryLaneWidth*.5f;
    static constexpr float terminalLaneCenter=innerLaneEdge+laneWidth;
    static constexpr float terminalHalfWidth=terminalLaneCenter+connectorHalfWidth;
    static constexpr float terminalTaperLength=95.f;
    static constexpr float deckThickness=1.02f;
    static constexpr float streetClearance=4.90f;
    static constexpr float waterClearance=2.80f;
    static constexpr float auxiliaryBuffer(float width) {
        return auxiliaryBufferWidth*std::min(width/auxiliaryLaneWidth,1.f);
    }
    static constexpr float laneCenter(unsigned lane) { return innerLaneEdge+(float(lane)+.5f)*laneWidth; }
    // Match the narrower link at the throat, then fan out to the 4 m
    // collector centres. M45's outer lanes move 35 cm on either side.
    static constexpr float auxiliaryCenterAt(float throatOffset,float distanceFromRamp) {
        const float target=throatOffset<connectorLaneCenter?auxiliaryLaneCenter:
            throatOffset<connectorLaneCenter+auxiliaryLaneWidth?auxiliaryLaneCenter+auxiliaryLaneWidth:
            auxiliaryLaneCenter+2.f*auxiliaryLaneWidth;
        const float delta=target-throatOffset;
        if (delta<-.36f || delta>.36f) return throatOffset;
        const float t=std::clamp(distanceFromRamp/(2.f*mouthBlendLength),0.f,1.f);
        return throatOffset+delta*(t*t*(3.f-2.f*t));
    }
    // Surface offsets use up × tangent to maintain positive mesh winding.
    // Travel along increasing stationing therefore uses the negative carriageway.
    static constexpr float travelSign(float side) { return -side; }
    static V3 axisCenter(unsigned trunk,float longitudinal);
    static std::span<const HighwayStation> beltwayPlan();
    static std::vector<V3> localRunway(V3 foot,V3 approach,unsigned trunk,V3 mergePoint,float side,bool entrance,
        float maxDistance=95.f);

    void build(const CityLayout&,bool reserveOnly=false);
    struct Segment { unsigned road, from; };
    const auto& sections() const { return sections_; }
    const auto& walls() const { return walls_; }
    const auto& medianOpenings() const { return medianOpenings_; }
    const auto& triangles() const { return triangles_; }
    // Broad-phase deck spans ordered by section and start station.
    std::vector<Segment> nearby(V3 lo,V3 hi) const;
    std::optional<HighwayContact> contact(V3 position,float tolerance=.55f) const;
    // Signed lateral distance to the uncovered section of a retained cut.
    float cutDistance(V3 p) const;
    bool reserves(V3 center,float radius=0.f) const;
    bool hasBarrier(unsigned section,float station,float side) const;
    HighwayBridgePlan bridgePlan(const CityLayout&) const;
    std::vector<HighwaySupport> supportPlan(const CityLayout& city) const { return bridgePlan(city).supports; }
    std::vector<jsd::SurfacePolygon> surface(unsigned section,const HighwayStation& a,const HighwayStation& b,
        std::array<float,2> from,std::array<float,2> to) const;
    std::vector<jsd::SurfacePolygon> surface(unsigned section,const HighwayStation& a,const HighwayStation& b,
        float left,float right) const {
        return surface(section,a,b,{left,right},{left,right});
    }
    std::vector<std::pair<float,float>> exposedEdge(unsigned section,unsigned segment,V3 a,V3 b) const;
    std::optional<std::pair<V3,V3>> recovery(V3 position,V3 heading) const;
private:
    struct Joins { std::vector<unsigned> source, merge; };
    std::vector<HighwaySection> sections_;
    std::vector<HighwayWall> walls_;
    std::vector<HighwayMedianOpening> medianOpenings_;
    std::vector<std::array<std::vector<std::pair<float,float>>,2>> wallRanges_;
    std::vector<V3> triangles_;
    struct IndexedSegment {
        Segment span;
        float minX, maxX, minZ, maxZ;
    };
    std::map<std::pair<int,int>,std::vector<IndexedSegment>> cells_;
    void gradeSections(const CityLayout&,const std::vector<Joins>& joins);
    void buildWalls(const CityLayout& city);
    bool sharesDeck(unsigned ramp,unsigned segment,unsigned trunk) const;
    bool sharesSurface(unsigned a,unsigned spanA,unsigned b,unsigned spanB) const;
};
}
