#include <algorithm>
#include <iterator>
#include "highway.hpp"
#include "city_layout.hpp"
#include "city/stadium.hpp"
#include "airport.hpp"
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
#include "highway/regional.hpp"

namespace relay {

using namespace highway_detail;

namespace {
constexpr float step=5.f;
constexpr float terminalInset=168.f, terminalWeld=38.f, ringLinkSetback=135.f;
constexpr float flyoverSetback=290.f, flyoverLanding=120.f;

float auxiliaryWidth(float relative,bool entrance,unsigned trunk,unsigned lanes,float fullLength) {
    const auto ease=[](float value) {
        const float u=rf::clamp(value);
        return u*u*u*(10.f+u*(-15.f+6.f*u));
    };
    const float along=entrance?relative:-relative;
    // The branch carries the lane on its own deck. Only blend the motorway
    // shoulder through the shared mouth instead of extending a parallel lane
    // past an exit or back ahead of an entrance.
    constexpr float fullLaneLead=5.f;
    const float mouth=ease((along+Highway::mouthBlendLength)/(Highway::mouthBlendLength-fullLaneLead));
    const float taper=1.f-ease((along-fullLength-3.f)/Highway::taperLength(trunk));
    return Highway::auxiliaryLaneWidth*float(lanes)*mouth*taper;
}
void addStation(HighwaySection& road,V3 p,V3 direction) {
    const auto distance=road.stations.empty()?0.f:road.stations.back().distance+
        rf::flatDistance(road.stations.back().center,p);
    road.stations.push_back({p,rightOf(direction),{0,1,0},distance});
}

void appendQuintic(HighwaySection& road,V3 start,V3 a,V3 b,V3 c,V3 d,V3 end,unsigned samples,bool includeStart) {
    for (unsigned i=includeStart?0u:1u;i<=samples;++i) {
        const float t=float(i)/float(samples),u=1.f-t,t2=t*t,u2=u*u;
        const auto p=start*(u2*u2*u)+a*(5.f*u2*u2*t)+b*(10.f*u2*u*t2)+
            c*(10.f*u2*t2*t)+d*(5.f*u*t2*t2)+end*(t2*t2*t);
        const auto direction=(a-start)*(u2*u2)+(b-a)*(4.f*u2*u*t)+(c-b)*(6.f*u2*t2)+
            (d-c)*(4.f*u*t2*t)+(end-d)*(t2*t2);
        addStation(road,p,direction);
    }
}

#include "highway/stadium_express.inc"

void buildBeltway(HighwaySection& ring) {
    struct Corner { V3 entry, exit, incoming, outgoing; float trim; };
    constexpr auto count=std::size(survey::beltway);
    std::array<V3,count> control;
    std::array<Corner,count> corners;
    for (std::size_t i=0;i<count;++i) control[i]=survey::worldPosition(survey::beltway[i].point);
    for (std::size_t i=0;i<count;++i) {
        const auto before=control[i]-control[(i+count-1)%count];
        const auto after=control[(i+1)%count]-control[i];
        const float trim=std::min(survey::beltway[i].trim*survey::metersPerUnit,
            .46f*std::min(rf::length(before),rf::length(after)));
        const auto in=rf::normalized(before),out=rf::normalized(after);
        corners[i]={control[i]-in*trim,control[i]+out*trim,in,out,trim};
    }
    addStation(ring,corners.back().exit,corners.back().outgoing);
    for (const auto& corner:corners) {
        const auto [entry,exit,in,out,trim]=corner;
        const V3 start=ring.stations.back().center;
        const auto straight=unsigned(std::ceil(rf::flatDistance(start,entry)/step));
        for (unsigned i=1;i<=straight;++i)
            addStation(ring,rf::mix(start,entry,float(i)/float(straight)),in);

        // The first and last three controls are collinear with the straights.
        // This keeps the tangent and curvature continuous at both joins.
        const auto a=entry+in*(trim*.36f),b=entry+in*(trim*.73f);
        const auto c=exit-out*(trim*.73f),d=exit-out*(trim*.36f);
        const auto samples=unsigned(std::ceil(trim*2.f/step));
        appendQuintic(ring,entry,a,b,c,d,exit,samples,false);
    }
}

std::pair<float,float> axisLimits(const HighwaySection& ring,unsigned trunk) {
    const V3 anchor=Highway::axisCenter(trunk,0.f);
    const V3 direction=rf::normalized(Highway::axisCenter(trunk,1.f)-anchor);
    float lower=std::numeric_limits<float>::infinity(),upper=-lower;
    for (std::size_t i=1;i<ring.stations.size();++i) {
        const auto a=ring.stations[i-1].center,b=ring.stations[i].center;
        const float sideA=rf::cross(a-anchor,direction).y,sideB=rf::cross(b-anchor,direction).y;
        if ((sideA>0.f)==(sideB>0.f)) continue;
        const V3 p=rf::mix(a,b,sideA/(sideA-sideB));
        const float coordinate=trunk==1u?p.z:p.x;
        lower=std::min(lower,coordinate);
        upper=std::max(upper,coordinate);
    }
    return {lower,upper};
}

void buildAxis(HighwaySection& road,const HighwaySection& ring,unsigned trunk) {
    const auto [lower,upper]=axisLimits(ring,trunk);
    const unsigned samples=unsigned(std::ceil((upper-lower-2.f*terminalInset)/step));
    const V3 heading=Highway::axisCenter(trunk,1.f)-Highway::axisCenter(trunk,0.f);
    for (unsigned i=0;i<=samples;++i) {
        const auto coordinate=rf::mix(lower+terminalInset,upper-terminalInset,float(i)/float(samples));
        addStation(road,Highway::axisCenter(trunk,coordinate),heading);
    }
}

// Sample long tangents and eased corners with the same station geometry as the ring.
// A branch starts and ends perpendicular to the beltway, outside its shoulder.
HighwaySection regionalRoad(const HighwaySection& ring,const regional::Route& route) {
    HighwaySection road{route.name,{},Highway::ringHalfWidth};
    const auto first=ring.at(route.from),last=ring.at(route.to);
    const auto firstPoint=first.at(-terminalInset),lastPoint=last.at(-terminalInset);
    const auto line=[&](V3 end,V3 direction) {
        const auto start=road.stations.back().center;
        const auto count=unsigned(std::ceil(rf::flatDistance(start,end)/step));
        for (unsigned j=1;j<=count;++j) addStation(road,rf::mix(start,end,float(j)/count),direction);
    };
    addStation(road,firstPoint,first.right*-1.f);
    std::vector<V3> points{firstPoint,first.at(-route.firstRun)};
    points.insert(points.end(),route.bends.begin(),route.bends.end());
    points.push_back(last.at(-route.lastRun));
    points.push_back(lastPoint);
    for (unsigned i=1;i+1u<points.size();++i) {
        const auto a=points[i]-points[i-1],b=points[i+1]-points[i];
        const float trim=.48f*std::min(rf::length(a),rf::length(b));
        const auto enter=rf::normalized(a),exit=rf::normalized(b);
        const auto start=points[i]-enter*trim,end=points[i]+exit*trim;
        line(start,enter);
        appendQuintic(road,start,start+enter*(trim*.36f),start+enter*(trim*.73f),
                      end-exit*(trim*.73f),end-exit*(trim*.36f),end,unsigned(std::ceil(2.f*trim/step)),false);
    }
    line(lastPoint,last.right);
    return road;
}

const std::array<HighwaySection,3>& mainlinePlan() {
    static const auto plan=[] {
        std::array<HighwaySection,3> routes{{{Highway::name,{},Highway::ringHalfWidth},
            {"M1 North-South Motorway",{},Highway::ringHalfWidth},{"M2 East-West Motorway",{},Highway::ringHalfWidth}}};
        routes[0].closed=true;
        buildBeltway(routes[0]);
        buildAxis(routes[1],routes[0],1u);
        buildAxis(routes[2],routes[0],2u);
        return routes;
    }();
    return plan;
}

void buildRampCurve(HighwaySection& ramp,V3 start,V3 startDirection,V3 end,V3 endDirection,
                    float startLimit,float endLimit) {
    const float span=rf::flatDistance(start,end);
    const auto a=start+startDirection*std::clamp(span*.42f,29.f,startLimit);
    const auto b=end-endDirection*std::clamp(span*.45f,37.f,endLimit);
    const float length=rf::flatDistance(start,a)+rf::flatDistance(a,b)+rf::flatDistance(b,end);
    const unsigned count=std::max(32u,unsigned(std::ceil(length/step)));
    for (unsigned i=0;i<=count;++i) {
        const float t=float(i)/float(count),u=1.f-t;
        const auto p=start*(u*u*u)+a*(3.f*u*u*t)+b*(3.f*u*t*t)+end*(t*t*t);
        const auto v=(a-start)*(u*u)+(b-a)*(2.f*u*t)+(end-b)*(t*t);
        addStation(ramp,p,v);
    }
}

void buildDirectConnector(HighwaySection& road,V3 start,V3 end,V3 incoming,V3 outgoing) {
    const float span=rf::flatDistance(start,end);
    // Keep the outside turn aligned with the two carriageways at its noses.
    const auto a=start+incoming*(span*.062f),b=start+incoming*(span*.132f);
    const auto c=end-outgoing*(span*.132f),d=end-outgoing*(span*.062f);
    const unsigned samples=unsigned(std::ceil((span+span*.264f)/step));
    appendQuintic(road,start,a,b,c,d,end,samples,true);
}

void buildFlyover(HighwaySection& road,V3 ringPoint,V3 radialPoint,V3 ringTangent,V3 radialTangent,bool fromRing) {
    // Peel away from the outside shoulder first. The central curve then has
    // room to pass above both through carriageways and land on the city side.
    const V3 outward=rightOf(ringTangent)*(fromRing?-1.f:1.f);
    const V3 outside=ringPoint+ringTangent*101.f+outward*43.f;
    appendQuintic(road,ringPoint,ringPoint+ringTangent*20.f,ringPoint+ringTangent*43.f,
        outside-ringTangent*43.f,outside-ringTangent*21.f,outside,25u,true);
    const V3 landingSide=rightOf(radialTangent)*(fromRing?-1.f:1.f);
    const V3 bridgeExit=radialPoint-radialTangent*(flyoverLanding+95.f)+landingSide*60.f;
    const V3 landingDirection=rf::normalized(radialTangent+landingSide*.30f);
    const float span=rf::flatDistance(outside,bridgeExit);
    appendQuintic(road,outside,outside+ringTangent*(span*.16f),outside+ringTangent*(span*.31f),
        bridgeExit-landingDirection*(span*.28f),bridgeExit-landingDirection*(span*.14f),bridgeExit,
        unsigned(std::ceil(span/step)),false);
    const float landing=rf::flatDistance(bridgeExit,radialPoint);
    appendQuintic(road,bridgeExit,bridgeExit+landingDirection*(landing*.18f),
        bridgeExit+landingDirection*(landing*.36f),radialPoint-radialTangent*(landing*.36f),
        radialPoint-radialTangent*(landing*.18f),radialPoint,unsigned(std::ceil(landing/step)),false);
    if (!fromRing) {
        const float total=road.length();
        std::ranges::reverse(road.stations);
        for (auto& station:road.stations) {
            station.distance=total-station.distance;
            station.right=station.right*(-1.f);
        }
    }
}

void buildDirectionalTurn(HighwaySection& road,V3 start,V3 end,V3 incoming,V3 outgoing,V3 junction) {
    // Clear the outer shoulders before climbing across the through lanes.
    // Each arc starts and ends with collinear controls so the shoulders weld
    // without a sudden change in heading or curvature.
    const auto outsideEntry=rightOf(incoming)*-47.f, outsideExit=rightOf(outgoing)*-47.f;
    const auto leave=start+incoming*101.f+outsideEntry;
    const auto arrive=end-outgoing*101.f+outsideExit;
    appendQuintic(road,start,start+incoming*18.f,start+incoming*40.f,leave-incoming*41.f,
        leave-incoming*18.f,leave,26u,true);
    // Each directional connection crosses the two carriageways on different
    // sides of the interchange. This avoids stacking all flyovers at its centre.
    const auto middle=junction+(outgoing-incoming)*92.f+
        (road.interchange==9u && road.mergeHighway==1u && outgoing.z<-.5f?outgoing*242.f-incoming*55.f:V3{});
    const auto diagonal=rf::normalized(incoming+outgoing);
    const float before=rf::flatDistance(leave,middle),after=rf::flatDistance(middle,arrive);
    appendQuintic(road,leave,leave+incoming*(before*.18f),leave+incoming*(before*.36f),
        middle-diagonal*(before*.34f),middle-diagonal*(before*.17f),middle,
        unsigned(std::ceil(before/step))+4u,false);
    appendQuintic(road,middle,middle+diagonal*(after*.17f),middle+diagonal*(after*.34f),
        arrive-outgoing*(after*.35f),arrive-outgoing*(after*.175f),arrive,
        unsigned(std::ceil(after/step))+4u,false);
    appendQuintic(road,arrive,arrive+outgoing*18.f,arrive+outgoing*41.f,end-outgoing*40.f,
        end-outgoing*18.f,end,26u,false);
}

void buildLocalRamp(HighwaySection& ramp,const HighwaySection& trunk,V3 foot,V3 approach) {
    foot.y=0.f;
    const auto at=trunk.at(ramp.mergeDistance);
    const auto join=at.at(ramp.mergeSide*(trunk.regionalLink()?trunk.linkAuxiliaryCenter():Highway::auxiliaryLaneCenter));
    const auto direction=tangent(at,Highway::travelSign(ramp.mergeSide)*(ramp.entrance?1.f:-1.f));
    if (ramp.interchange==70u && ramp.entrance) {
        const V3 middle{-2209,0,2382},axis=rf::normalized(V3{.41f,0,1});
        appendQuintic(ramp,foot,foot+approach*30.f,foot+approach*60.f,
            middle-axis*49.f,middle-axis*24.f,middle,48u,true);
        appendQuintic(ramp,middle,middle+axis*51.f,middle+axis*102.f,
            join-direction*76.f,join-direction*38.f,join,88u,false);
        return;
    }
    if (ramp.interchange==71u && !ramp.entrance) {
        // Follow the north gate median until clear of the surface junction.
        const V3 middle{-1954,0,2250},axis{0,0,1};
        appendQuintic(ramp,foot,foot+approach*22.f,foot+approach*44.f,
            middle-axis*49.f,middle-axis*24.f,middle,48u,true);
        appendQuintic(ramp,middle,middle+axis*51.f,middle+axis*102.f,
            join-direction*76.f,join-direction*38.f,join,88u,false);
        return;
    }
    if (ramp.interchange==airport::interchange && ramp.mergeSide>0.f) {
        // Cross the Beltway away from the gore. The final curve approaches
        // the receiving lane from the outer shoulder on both flyovers.
        const auto runIn=join-direction*201.f+at.right*(ramp.mergeSide*47.f);
        const float span=rf::flatDistance(foot,runIn);
        const float departure=std::min(120.f,.23f*span);
        appendQuintic(ramp,foot,foot+approach*(.49f*departure),foot+approach*departure,
            runIn-direction*(.23f*span),runIn-direction*(.105f*span),runIn,
            unsigned(std::ceil((span+departure*.5f)/step)),true);
        appendQuintic(ramp,runIn,runIn+direction*39.f,runIn+direction*83.f,
            join-direction*81.f,join-direction*37.f,join,44u,false);
        return;
    }
    if (ramp.entrance) {
        buildRampCurve(ramp,foot,approach,join,direction,127.f,150.f);
        return;
    }

    // Stations run toward the motorway even on exits. Align the last three
    // control points so an exiting car begins turning with zero curvature.
    // The short inner stadium slip needs a straight deceleration run
    // between the auxiliary lane and the start of its local curve.
    const bool shortSlip=ramp.interchange==stadium::interchange && ramp.mergeSide>0.f;
    const auto start=shortSlip?join-direction*11.f:join;
    const float span=rf::flatDistance(foot,start);
    const float approachArm=std::clamp(span*.46f,shortSlip?12.f:30.f,155.f);
    const float mouthArm=std::clamp(span*.51f,shortSlip?14.f:42.f,165.f);
    const auto a=foot+approach*(.52f*approachArm);
    const auto b=foot+approach*approachArm;
    const auto c=start-direction*mouthArm;
    const auto d=start-direction*(.53f*mouthArm);
    const auto count=std::max(32u,unsigned(std::ceil((approachArm+rf::flatDistance(b,c)+mouthArm)/step)));
    appendQuintic(ramp,foot,a,b,c,d,start,count,true);
    if (shortSlip)
        appendQuintic(ramp,start,start+direction*2.2f,start+direction*4.4f,
                      join-direction*4.4f,join-direction*2.2f,join,6u,false);
}

V3 crossingPoint(const HighwaySection& first,const HighwaySection& second,V3 around) {
    const auto a=first.at(closestStation(first,around)),b=second.at(closestStation(second,around));
    const auto u=tangent(a),v=tangent(b);
    const float scale=rf::cross(b.center-a.center,v).y/rf::cross(u,v).y;
    return a.center+u*scale;
}

void quad(std::vector<V3>& mesh,V3 a,V3 b,V3 c,V3 d) {
    mesh.insert(mesh.end(),{a,b,c,a,c,d});
}
}

HighwayStation HighwaySection::at(float distance) const {
    distance=std::clamp(distance,0.f,length());
    const auto stop=std::upper_bound(stations.begin(),stations.end(),distance,
        [](float value,const HighwayStation& station){return value<station.distance;});
    if (stop==stations.end()) return stations.back();
    const auto& a=*std::prev(stop);
    const auto& b=*stop;
    const float t=(distance-a.distance)/(b.distance-a.distance);
    return {rf::mix(a.center,b.center,t),rf::normalized(rf::mix(a.right,b.right,t)),
        rf::normalized(rf::mix(a.normal,b.normal,t)),distance,
        {rf::mix(a.auxiliaryWidth[0],b.auxiliaryWidth[0],t),rf::mix(a.auxiliaryWidth[1],b.auxiliaryWidth[1],t)},
        rf::mix(a.crossfall,b.crossfall,t)};
}

float HighwaySection::edge(const HighwayStation& station,float side) const {
    const float extra=station.auxiliary(side);
    const float run=std::min(station.distance,length()-station.distance);
    const float scale=mainline() && !ring()?smoothUnit(run/Highway::terminalTaperLength):1.f;
    return side*rf::mix(Highway::terminalHalfWidth,halfWidth+extra+Highway::auxiliaryBuffer(extra),scale);
}

float HighwaySection::laneHalfWidth() const {
    return mainline()?Highway::outerLaneEdge:float(lanes())*Highway::rampLaneWidth*.5f;
}

unsigned HighwaySection::lanes() const {
    return mainline()?Highway::lanesPerDirection:!connector()?1u:stadiumBranch()?Highway::stadiumLanes:2u;
}

float HighwaySection::outerLinkLane() const {
    return laneHalfWidth()-Highway::rampLaneWidth*.5f;
}

float HighwaySection::linkAuxiliaryCenter() const {
    return laneHalfWidth()+Highway::auxiliaryBufferWidth+Highway::auxiliaryLaneWidth*.5f;
}

float HighwaySection::nearestLinkLane(float offset) const {
    if (lanes()==1u || (lanes()==3u && std::abs(offset)<Highway::rampLaneWidth*.5f)) return 0.f;
    return std::copysign(outerLinkLane(),offset);
}

float HighwaySection::station(float distance) const {
    if (!ring()) return std::clamp(distance,0.f,length());
    const float wrapped=std::fmod(distance,length());
    return wrapped<0.f?wrapped+length():wrapped;
}

V3 Highway::axisCenter(unsigned trunk,float longitudinal) {
    if (trunk==1u) {
        constexpr float slope=(88.75f-220.1f)/(2023.5f+2130.f);
        return {220.1f+(longitudinal+2130.f)*slope,0.f,longitudinal};
    }
    constexpr float slope=(262.7f+17.75f)/(2059.f+2193.9f);
    return {longitudinal,0.f,-17.75f+(longitudinal+2193.9f)*slope};
}

std::span<const HighwayStation> Highway::beltwayPlan() {
    return mainlinePlan().front().stations;
}

std::vector<V3> Highway::localRunway(V3 foot,V3 approach,unsigned trunk,V3 mergePoint,float side,bool entrance,
                                    float maxDistance) {
    const auto& road=mainlinePlan().at(trunk);
    HighwaySection ramp{{},{},rampHalfWidth,closestStation(road,mergePoint),side,0u,0.f,entrance};
    buildLocalRamp(ramp,road,foot,approach);
    std::vector<V3> runway;
    for (const auto& station:ramp.stations) {
        runway.push_back(station.center);
        if (station.distance>=maxDistance) break;
    }
    return runway;
}

void Highway::build(const CityLayout& city,bool reserveOnly) {
    sections_.clear();
    walls_.clear();
    wallRanges_.clear();
    triangles_.clear();
    cells_.clear();
    const auto& plan=mainlinePlan();
    constexpr auto terminalLinks=4u*std::size(survey::beltwayInterchanges);
    constexpr unsigned crossCityLinks=8u;
    sections_.reserve(plan.size()+std::size(survey::beltwayAccess)+city.motorwayApproaches().size()+
        terminalLinks+crossCityLinks+std::size(regional::routes)*9u+4u);
    sections_.assign(plan.begin(),plan.end());
    const auto trunkCount=unsigned(plan.size());
    const auto indexSection=[&](unsigned index) {
        const auto& road=sections_[index];
        for (unsigned i=0;i+1<road.stations.size();++i) {
            const auto [lo,hi]=bounds(footprint(road,i));
            // The grading pass only changes elevation. Keep the same padded XZ
            // envelope used for cell assignment, including the seam tolerance.
            const IndexedSegment segment{{index,i},lo.x-2.f,hi.x+2.f,lo.z-2.f,hi.z+2.f};
            for (int x=cell(segment.minX);x<=cell(segment.maxX);++x)
                for (int z=cell(segment.minZ);z<=cell(segment.maxZ);++z)
                    cells_[{x,z}].push_back(segment);
        }
    };
    const auto localAccess=[&](std::string_view label,unsigned streetIndex,unsigned trunk,float merge,float side,
                                bool entrance,unsigned interchange) {
        const auto& street=city.streets()[streetIndex];
        HighwaySection ramp{label,{},rampHalfWidth,merge,side,streetIndex,street.length,entrance};
        ramp.interchange=interchange;
        ramp.mergeHighway=trunk;
        buildLocalRamp(ramp,sections_[trunk],street.at(street.length),street.heading(street.length,true));
        sections_.push_back(std::move(ramp));
    };
    for (unsigned index=0;index<std::size(survey::beltwayAccess);++index) {
        const auto& access=survey::beltwayAccess[index];
        const auto& street=city.streetBetween(access.junction,survey::firstRampTerminal+index);
        localAccess(access.name,unsigned(&street-city.streets().data()),0u,
            closestStation(sections_.front(),survey::worldPosition(access.merge)),access.side,access.entrance,index/4u+1u);
    }
    const auto buildApproach=[&](const MotorwayApproach& access) {
        const auto& road=sections_[access.trunk];
        const float merge=road.ring()?road.station(access.mergeAt):
            closestStation(road,axisCenter(access.trunk,access.mergeAt));
        localAccess(city.streets()[access.street].name,access.street,access.trunk,merge,
            access.side,access.entrance,access.interchange);
    };
    for (const auto& access:city.motorwayApproaches())
        if (access.interchange!=airport::interchange && !access.appendedBeltway) buildApproach(access);

    enum class LinkPlan { Direct, Terminal, BeltwayFlyover, DirectionalFlyover, Outer };
    const auto link=[&](unsigned source,unsigned target,float from,float to,float incoming,float outgoing,
                        unsigned key,LinkPlan shape,V3 junction={}) {
        const auto start=sections_[source].at(from),end=sections_[target].at(to);
        const bool terminal=shape==LinkPlan::Terminal;
        const bool flyover=shape==LinkPlan::BeltwayFlyover || shape==LinkPlan::DirectionalFlyover;
        HighwaySection connector{flyover?"Directional Motorway Flyover":"Motorway Link",
            {},connectorHalfWidth,to,-outgoing,0u,0.f,true};
        connector.interchange=key;
        connector.mergeHighway=target;
        connector.sourceHighway=source;
        connector.sourceMergeDistance=from;
        connector.sourceMergeSide=-incoming;
        connector.sourceTerminal=terminal && source!=0u;
        connector.mergeTerminal=terminal && target!=0u;
        connector.directionalFlyover=shape==LinkPlan::DirectionalFlyover;
        const auto fromPoint=start.at(-incoming*(connector.sourceTerminal?terminalLaneCenter:connectorLaneCenter));
        const auto toPoint=end.at(-outgoing*(connector.mergeTerminal?terminalLaneCenter:connectorLaneCenter));
        const auto arrival=tangent(start,incoming),departure=tangent(end,outgoing);
        switch (shape) {
        case LinkPlan::Outer: {
            // Two opposed two-lane express decks per link. End tangents and
            // auxiliary lanes belong to the same carriageways as the route graph.
            const bool east=key==56u || key==57u;
            const bool forward=key==56u || key==58u;
            connector.name=east?"East Heights Link":"South Coast Link";
            const V3 axis=rf::normalized(east?V3{.49f,0,1.f}:V3{-1.f,0,-.12f})*(forward?1.f:-1.f);
            const auto middle=junction-rightOf(axis)*(east?17.f:11.f)+(key==59u?V3{0,0,280.f}:V3{});
            const auto curve=[&](V3 p,V3 t,V3 q,V3 u,bool first) {
                const float length=rf::flatDistance(p,q);
                const float l=first?std::min(233.f,length*.26f):length*.20f;
                const float r=first?length*.20f:std::min(233.f,length*.26f);
                // The southbound deck clears the inside of the East Heights
                // bend before it crosses the M5 on its own level.
                // South Coast westbound fans away from both carriageways
                // to gain clearance before crossing the curved approaches.
                const V3 outward=key==57u?V3{250.f,0,0}:key==59u?V3{-278.f,0,213.f}:V3{};
                const V3 inward=key==57u?V3{260.f,0,0}:key==59u?V3{266.f,0,350.f}:V3{};
                appendQuintic(connector,p,p+t*l,p+t*(2.f*l)+(first?outward:V3{}),
                              q-u*(2.f*r)+(first?V3{}:inward),q-u*r,q,
                              unsigned(std::ceil(length/4.2f)),first);
            };
            curve(fromPoint,arrival,middle,axis,true);
            curve(middle,axis,toPoint,departure,false);
            break;
        }
        case LinkPlan::DirectionalFlyover:
            buildDirectionalTurn(connector,fromPoint,toPoint,arrival,departure,junction);
            break;
        case LinkPlan::BeltwayFlyover:
            if (!source) buildFlyover(connector,fromPoint,toPoint,arrival,departure,true);
            else buildFlyover(connector,toPoint,fromPoint,departure*(-1.f),arrival*(-1.f),false);
            break;
        case LinkPlan::Direct:
            buildDirectConnector(connector,fromPoint,toPoint,arrival,departure);
            break;
        case LinkPlan::Terminal:
            buildRampCurve(connector,fromPoint,arrival,toPoint,departure,260.f,260.f);
            break;
        }
        sections_.push_back(std::move(connector));
    };
    const bool outerNetwork=!reserveOnly || std::ranges::any_of(city.motorwayApproaches(),[](const auto& a) {
        return a.appendedBeltway && a.trunk!=0u;
    });
    const auto terminal=[&](unsigned trunk,V3 around,unsigned key) {
        const auto& ring=sections_.front();
        const auto& axis=sections_[trunk];
        const bool atStart=closestStation(axis,around)<axis.length()*.5f;
        const float intoCity=atStart?1.f:-1.f;
        const float cut=atStart?terminalWeld:axis.length()-terminalWeld;
        const float crossing=closestStation(ring,around);
        constexpr float clockwise=-1.f;
        const float landing=cut+intoCity*flyoverLanding;
        if (key==7u && outerNetwork) {
            // At Southgate the middle pair of lanes now carries through traffic
            // below the M40 to the M4. Both turns diverge on the outer lanes.
            link(0u,trunk,ring.station(crossing+171.f),287.f,clockwise,intoCity,key,LinkPlan::Direct);
            link(trunk,0u,287.f,ring.station(crossing-171.f),-intoCity,clockwise,key,LinkPlan::Direct);
            link(0u,trunk,crossing-363.f,landing,1.f,intoCity,key,LinkPlan::DirectionalFlyover,around);
            link(trunk,0u,landing,crossing+377.f,-intoCity,1.f,key,LinkPlan::DirectionalFlyover,around);
            return;
        }
        link(0u,trunk,ring.station(crossing-clockwise*ringLinkSetback),cut,clockwise,intoCity,key,LinkPlan::Terminal);
        link(trunk,0u,cut,ring.station(crossing+clockwise*ringLinkSetback),-intoCity,clockwise,key,LinkPlan::Terminal);
        link(0u,trunk,ring.station(crossing-flyoverSetback),landing,1.f,intoCity,key,LinkPlan::BeltwayFlyover);
        link(trunk,0u,landing,ring.station(crossing+flyoverSetback),-intoCity,1.f,key,LinkPlan::BeltwayFlyover);
    };
    for (unsigned index=0;index<std::size(survey::beltwayInterchanges);++index) {
        const auto& crossing=survey::beltwayInterchanges[index].crossing;
        terminal((index%2u)?2u:1u,survey::worldPosition(crossing),5u+index);
    }
    const auto crossingLinks=[&](unsigned first,unsigned second,V3 around,unsigned key) {
        const auto position=crossingPoint(sections_[first],sections_[second],around);
        const float firstCross=closestStation(sections_[first],position);
        const float secondCross=closestStation(sections_[second],position);
        for (const bool reverse:{false,true}) {
            const auto source=reverse?second:first,target=reverse?first:second;
            const float from=reverse?secondCross:firstCross,to=reverse?firstCross:secondCross;
            const auto& in=sections_[source];
            const auto& out=sections_[target];
            const auto along=tangent(in.at(from)),away=tangent(out.at(to));
            for (const float incoming:{-1.f,1.f}) for (const float outgoing:{-1.f,1.f}) {
                const bool rightTurn=rf::cross(along*incoming,away*outgoing).y<0.f;
                const float bend=rightTurn?355.f:300.f;
                const float sourceMerge=in.station(from-incoming*bend);
                // Southbound M1 has a nearby surface exit. Give the flyover a
                // separate landing south of the existing merge envelope.
                const float landing=!rightTurn && target==1u && outgoing<0.f?694.f:bend;
                const float targetMerge=out.station(to+outgoing*landing);
                link(source,target,sourceMerge,targetMerge,incoming,outgoing,key,
                    rightTurn?LinkPlan::Direct:LinkPlan::DirectionalFlyover,position);
            }
        }
    };
    crossingLinks(1u,2u,{},9u);
    // Append the newer interchanges so established motorway section IDs remain valid.
    for (const auto& access:city.motorwayApproaches())
        if (access.interchange==airport::interchange || (access.appendedBeltway && !access.trunk && access.interchange<60u)) buildApproach(access);

    // Keep established section IDs stable for races and saved road references. During
    // the initial suburban survey the regional feeds do not exist yet.
    if (outerNetwork) {
        // Append each new corridor after the published section IDs. Save files,
        // event routes and traffic reference these numbers.
        const unsigned base=unsigned(sections_.size());
        constexpr unsigned existing=3;
        unsigned portway=0;
        for (unsigned i=0;i<existing;++i) sections_.push_back(regionalRoad(sections_.front(),regional::routes[i]));
        for (unsigned i=0;i<std::size(regional::routes);++i) {
            const auto& route=regional::routes[i];
            const unsigned trunk=i<existing?base+i:unsigned(sections_.size());
            if (route.number==6u) portway=trunk;
            if (i>=existing) sections_.push_back(regionalRoad(sections_.front(),route));
            for (const bool end:{false,true}) {
                const auto& belt=sections_.front();
                const float split=end?route.to:route.from;
                const float dir=end?-1.f:1.f;
                const float cut=end?sections_[trunk].length()-terminalWeld:terminalWeld;
                const float landing=cut+dir*flyoverLanding;
                const unsigned key=route.junction+unsigned(end);
                if (key==40u) {
                    link(0u,trunk,belt.station(split-171.f),287.f,1.f,dir,key,LinkPlan::Direct);
                    link(trunk,0u,287.f,belt.station(split+187.f),-dir,1.f,key,LinkPlan::Direct);
                    const auto center=belt.at(split).center;
                    link(0u,trunk,split+377.f,landing,-1.f,dir,key,LinkPlan::DirectionalFlyover,center);
                    link(trunk,0u,landing,split-377.f,-dir,-1.f,key,LinkPlan::DirectionalFlyover,center);
                    continue;
                }
                link(0u,trunk,belt.station(split-ringLinkSetback),cut,1.f,dir,key,LinkPlan::Terminal);
                link(trunk,0u,cut,belt.station(split+ringLinkSetback),-dir,1.f,key,LinkPlan::Terminal);
                link(0u,trunk,belt.station(split+flyoverSetback),landing,-1.f,dir,key,LinkPlan::BeltwayFlyover);
                link(trunk,0u,landing,belt.station(split-flyoverSetback),-dir,-1.f,key,LinkPlan::BeltwayFlyover);
            }
            for (const auto& a:city.motorwayApproaches()) if (a.appendedBeltway && a.trunk==route.number && a.interchange<60u)
                localAccess(city.streets()[a.street].name,a.street,trunk,a.mergeAt,a.side,a.entrance,a.interchange);
        }
        // Direct two-way M1 / M4 continuation across the southern ring.
        link(1u,base,terminalWeld,terminalWeld,-1.f,1.f,40u,LinkPlan::Terminal);
        link(base,1u,terminalWeld,terminalWeld,-1.f,1.f,7u,LinkPlan::Terminal);
        // Keep existing indices stable. South Coast passes outside Southgate.
        // East Heights follows the flank between the ridge and Northstar.
        constexpr V3 east{-3620,0,-140},coast{1100,0,-3760};
        link(base,base+1,6970.f,4250.f,1.f,-1.f,56u,LinkPlan::Outer,east);
        link(base+1,base,3970.f,6910.f,1.f,-1.f,57u,LinkPlan::Outer,east);
        link(portway,base,3980.f,1440.f,1.f,1.f,58u,LinkPlan::Outer,coast);
        link(base,portway,1410.f,4100.f,-1.f,-1.f,59u,LinkPlan::Outer,coast);
        // Keep all published section IDs. The last four host keys refer to the
        // four one-way regional connectors in the order they were built.
        const std::array<unsigned,8> hosts{base+2u,base,base+1u,portway,
            unsigned(sections_.size()-4),unsigned(sections_.size()-3),
            unsigned(sections_.size()-2),unsigned(sections_.size()-1)};
        for (const auto& a:city.motorwayApproaches()) if (a.appendedBeltway && a.interchange>=60u && a.interchange<70u)
            localAccess(city.streets()[a.street].name,a.street,a.trunk?hosts.at(a.interchange-60u):0u,
                        a.mergeAt,a.side,a.entrance,a.interchange);
    }

    const auto addAuxiliary=[&](unsigned mainline,float merge,float side,bool entrance,unsigned lanes) {
        auto& road=sections_[mainline];
        // An inside lane on a bend is shorter than the centreline. Keep its full
        // width until the lane itself has supplied the speed-change distance.
        const float minimum=accelerationLength(mainline);
        float fullLength=minimum;
        if (!road.ring()) {
            const float direction=travelSign(side)*(entrance?1.f:-1.f);
            const float lateral=side*(road.laneHalfWidth()+auxiliaryBufferWidth+float(lanes)*auxiliaryLaneWidth*.5f);
            auto previous=road.at(merge).at(lateral);
            float run=0.f;
            const float available=direction>0.f?road.length()-merge:merge;
            for (float along=2.f;along<=available && run<minimum;along+=2.f) {
                const auto point=road.at(merge+along*direction).at(lateral);
                run+=rf::flatDistance(previous,point);
                fullLength=std::max(fullLength,along);
                previous=point;
            }
        }
        for (auto& station:road.stations) {
            const float relative=relativeStation(road,station.distance,merge)*travelSign(side);
            auto& width=station.auxiliaryWidth[side>0.f];
            width=std::max(width,auxiliaryWidth(relative,entrance,mainline,lanes,fullLength));
        }
    };
    for (const auto& ramp:std::span(sections_).subspan(trunkCount)) {
        if (ramp.mainline()) continue;
        if (!ramp.mergeTerminal)
            addAuxiliary(ramp.mergeHighway,ramp.mergeDistance,ramp.mergeSide,ramp.entrance,ramp.lanes());
        if (ramp.connector() && !ramp.sourceTerminal)
            addAuxiliary(ramp.sourceHighway,ramp.sourceMergeDistance,ramp.sourceMergeSide,false,ramp.lanes());
    }
    auto& ring=sections_.front();
    ring.stations.back().center=ring.stations.front().center;
    ring.stations.back().right=ring.stations.front().right;
    ring.stations.back().auxiliaryWidth=ring.stations.front().auxiliaryWidth;
    for (unsigned i=0;i<sections_.size();++i) indexSection(i);

    // Suburban growth needs only the planar corridors. Assign heights,
    // collision triangles and walls once, after its access roads exist.
    if (reserveOnly) return;
    std::vector<Joins> joins(sections_.size());
    const auto resolveMouths=[&] {
        for (unsigned index=trunkCount;index<sections_.size();++index) {
            auto& ramp=sections_[index];
            if (ramp.mainline()) continue;
            const unsigned count=unsigned(ramp.stations.size()-1u);
            if (joins[index].merge.empty()) ramp.levelStart=count;
            const auto record=[&](unsigned crossing,unsigned trunk,std::vector<unsigned>& joined) {
                const auto& road=sections_[trunk];
                joined.push_back(crossing);
                joined.push_back(crossing+1u);
                joined.push_back(crossing?crossing-1u:(road.ring()?unsigned(road.stations.size()-2u):0u));
                joined.push_back(crossing+2u<road.stations.size()?crossing+2u:(road.ring()?1u:crossing+1u));
            };
            // Connect only the contiguous ramp mouth. A flyover can cross the same
            // highway again farther along, where it needs full vertical separation.
            const auto connectMouth=[&](unsigned trunk,bool source,std::vector<unsigned>& joined) {
                // Collectors only widen. Resume at the first unjoined span when the
                // M45 adds pavement alongside an existing mouth (e.g. Beacon Ridge).
                const unsigned joinedSpans=source?ramp.sourceLevelEnd:count-ramp.levelStart;
                for (unsigned offset=joinedSpans;offset<count;++offset) {
                    const unsigned span=source?offset:count-offset-1u;
                    const auto face=footprint(ramp,span);
                    const auto [lo,hi]=bounds(face);
                    bool touching=false;
                    for (const auto crossing:nearby(lo,hi)) {
                        if (crossing.road!=trunk || !jsd::footprintsOverlap(face,footprint(sections_[trunk],crossing.from)))
                            continue;
                        touching=true;
                        record(crossing.from,trunk,joined);
                    }
                    if (!touching) break;
                    if (source) ramp.sourceLevelEnd=span+1u;
                    else ramp.levelStart=span;
                }
            };
            if (ramp.connector()) connectMouth(ramp.sourceHighway,true,joins[index].source);
            connectMouth(ramp.mergeHighway,false,joins[index].merge);
            for (auto* joined:{&joins[index].source,&joins[index].merge}) {
                std::ranges::sort(*joined);
                joined->erase(std::ranges::unique(*joined).begin(),joined->end());
            }
            if (joins[index].merge.empty() || (ramp.connector() && joins[index].source.empty()))
                throw std::logic_error(std::string(ramp.name)+" has no merge footprint");
        }
    };
    resolveMouths();
    gradeSections(city,joins);

    // Keep the baked profiles and all existing section IDs intact. The bores
    // have a separate vertical alignment below the surface survey.
    if (outerNetwork) {
        const auto m5=std::ranges::find(sections_,std::string_view{"M5 Northstar"},&HighwaySection::name);
        if (m5==sections_.end()) throw std::logic_error("Stadium Express requires M5");
        const auto northstar=unsigned(m5-sections_.begin()),first=unsigned(sections_.size());
        for (const bool north:{true,false}) {
            auto connector=stadiumExpress(sections_,northstar,north);
            addAuxiliary(connector.sourceHighway,connector.sourceMergeDistance,connector.sourceMergeSide,false,connector.lanes());
            addAuxiliary(connector.mergeHighway,connector.mergeDistance,connector.mergeSide,true,connector.lanes());
            sections_.push_back(std::move(connector));
        }
        for (const auto& a:city.motorwayApproaches()) if (a.interchange==70u || a.interchange==71u) {
            const auto host=first+(a.interchange-70u);
            const auto& road=sections_[host];
            const float distance=closestStation(road,{a.interchange==70u?-2048.f:-1994.f,0,a.mergeAt});
            localAccess(city.streets()[a.street].name,a.street,host,distance,a.side,a.entrance,a.interchange);
            addAuxiliary(host,distance,a.side,a.entrance,1u);
        }
        cells_.clear();
        for (unsigned i=0;i<sections_.size();++i) indexSection(i);
        joins.resize(sections_.size());
        resolveMouths();
        for (unsigned i=first;i<sections_.size();++i) gradeStadium(sections_,sections_[i],city);
    }
    const auto findGap=[&](const HighwaySection& ramp,unsigned first,unsigned end,unsigned trunk,float side,float merge,
                           float& gapStart,float& gapEnd) {
        const auto& road=sections_[trunk];
        std::vector<std::pair<float,float>> openings;
        for (unsigned i=first;i<end;++i) {
            const auto face=footprint(ramp,i);
            const auto [lo,hi]=bounds(face);
            for (const auto segment:nearby(lo,hi)) {
                if (segment.road!=trunk) continue;
                const auto& a=road.stations[segment.from];
                const auto& b=road.stations[segment.from+1u];
                const auto covered=jsd::footprintInterval(a.at(road.edge(a,side)),b.at(road.edge(b,side)),face);
                if (!covered) continue;
                const auto relative=[&](float t) {
                    return relativeStation(road,rf::mix(a.distance,b.distance,t),merge);
                };
                openings.emplace_back(relative(covered->first),relative(covered->second));
            }
        }
        // A tapered shoulder can cross the ramp boundary more than once. Keep
        // a contiguous opening rather than including a barrier between cuts.
        std::ranges::sort(openings);
        gapStart=gapEnd=0.f;
        if (!openings.empty()) {
            auto [openingStart,openingEnd]=openings.front();
            for (const auto& [nextStart,nextEnd]:std::span(openings).subspan(1u)) {
                if (nextStart<=openingEnd+.006f) {
                    openingEnd=std::max(openingEnd,nextEnd);
                    continue;
                }
                if (openingEnd-openingStart>gapEnd-gapStart) { gapStart=openingStart; gapEnd=openingEnd; }
                openingStart=nextStart;
                openingEnd=nextEnd;
            }
            if (openingEnd-openingStart>gapEnd-gapStart) { gapStart=openingStart; gapEnd=openingEnd; }
        }
        if (gapEnd<=gapStart)
            throw std::logic_error(std::string(ramp.name)+" lacks a shared deck edge at junction "+
                std::to_string(ramp.interchange)+", motorway "+std::to_string(trunk));
    };
    for (unsigned index=trunkCount;index<sections_.size();++index) {
        auto& ramp=sections_[index];
        if (ramp.mainline()) continue;
        const auto terminalGap=[&](unsigned trunk,float merge,const std::vector<unsigned>& mouth,float& start,float& end) {
            const auto& road=sections_[trunk];
            start=road.stations[mouth.front()].distance-merge;
            end=road.stations[mouth.back()].distance-merge;
        };
        if (ramp.mergeTerminal)
            terminalGap(ramp.mergeHighway,ramp.mergeDistance,joins[index].merge,ramp.mergeGapStart,ramp.mergeGapEnd);
        else
            findGap(ramp,ramp.levelStart,unsigned(ramp.stations.size()-1),ramp.mergeHighway,
                ramp.mergeSide,ramp.mergeDistance,ramp.mergeGapStart,ramp.mergeGapEnd);
        if (ramp.sourceTerminal)
            terminalGap(ramp.sourceHighway,ramp.sourceMergeDistance,joins[index].source,ramp.sourceGapStart,ramp.sourceGapEnd);
        else if (ramp.connector())
            findGap(ramp,0u,ramp.sourceLevelEnd,ramp.sourceHighway,
                ramp.sourceMergeSide,ramp.sourceMergeDistance,ramp.sourceGapStart,ramp.sourceGapEnd);
    }
    for (unsigned index=0;index<sections_.size();++index) {
        const auto& road=sections_[index];
        for (unsigned i=0;i+1<road.stations.size();++i) {
            const auto& a=road.stations[i];
            const auto& b=road.stations[i+1];
            for (const auto& face:surface(index,a,b,{road.edge(a,-1.f),road.edge(a,1.f)},
                                           {road.edge(b,-1.f),road.edge(b,1.f)})) {
                for (std::size_t corner=2;corner<face.size();++corner) {
                    const auto from=face[0].position,mid=face[corner-1].position,to=face[corner].position;
                    if (rf::cross(mid-from,to-from).y>1.e-6f)
                        triangles_.insert(triangles_.end(),{from,mid,to});
                }
            }
        }
    }
    buildWalls(city);
    const auto append=[&](const HighwayWallFace& face) {
        const auto& [a,b,c,d]=face.corners;
        quad(triangles_,a,b,c,d);
    };
    for (const auto& wall:walls_) {
        for (std::size_t i=1;i<wall.joints.size();++i)
            for (const auto& face:wall.span(i-1)) append(face);
        if (!wall.closed)
            for (const bool start:{true,false})
                for (const auto& face:wall.cap(start)) append(face);
    }
}

bool Highway::sharesDeck(unsigned ramp,unsigned segment,unsigned trunk) const {
    const auto& road=sections_[ramp];
    return !road.mainline() && ((trunk==road.mergeHighway && segment>=road.levelStart) ||
        (trunk==road.sourceHighway && segment<road.sourceLevelEnd));
}

bool Highway::sharesSurface(unsigned a,unsigned spanA,unsigned b,unsigned spanB) const {
    const auto& road=sections_[b];
    // A slip lane can join a multi-lane connector directly. Clip both
    // wall edges and the overlapping pavement as for an ordinary trunk.
    if (sharesDeck(a,spanA,b) || sharesDeck(b,spanB,a)) return true;
    if (road.mainline() || sections_[a].mainline()) return false;
    return (spanB>=road.levelStart && sharesDeck(a,spanA,road.mergeHighway)) ||
        (road.connector() && spanB<road.sourceLevelEnd && sharesDeck(a,spanA,road.sourceHighway));
}

std::vector<Highway::Segment> Highway::nearby(V3 lo,V3 hi) const {
    std::vector<Segment> hits;
    for (int x=cell(lo.x);x<=cell(hi.x);++x) for (int z=cell(lo.z);z<=cell(hi.z);++z) {
        const auto found=cells_.find({x,z});
        if (found!=cells_.end()) for (const auto& segment:found->second) hits.push_back(segment.span);
    }
    const auto order=[](Segment s) { return std::pair{s.road,s.from}; };
    std::ranges::sort(hits,{},order);
    hits.erase(std::ranges::unique(hits,{},order).begin(),hits.end());
    return hits;
}

std::vector<jsd::SurfacePolygon> Highway::surface(unsigned section,const HighwayStation& a,const HighwayStation& b,
    std::array<float,2> from,std::array<float,2> to) const {
    const auto points=std::array{a.at(from[0]),b.at(to[0]),b.at(to[1]),a.at(from[1])};
    std::vector<jsd::SurfacePolygon> faces{{{points[0],a.distance,from[0]},{points[1],b.distance,to[0]},
        {points[2],b.distance,to[1]},{points[3],a.distance,from[1]}}};
    const auto& road=sections_[section];
    if (road.mainline()) return faces;
    const auto next=std::upper_bound(road.stations.begin(),road.stations.end(),a.distance,
        [](float value,const HighwayStation& station){return value<station.distance;});
    const auto segment=unsigned(std::max(std::ptrdiff_t{},std::distance(road.stations.begin(),next)-1));
    if (segment>=road.sourceLevelEnd && segment<road.levelStart) return faces;
    const auto [lo,hi]=bounds(points);
    for (const auto crossing:nearby(lo,hi)) {
        if (crossing.road>=section || faces.empty()) break;
        if (!sharesSurface(section,segment,crossing.road,crossing.from)) continue;
        const auto cut=footprint(sections_[crossing.road],crossing.from);
        if (jsd::footprintsOverlap(points,cut)) jsd::subtractFootprint(faces,cut);
    }
    return faces;
}

std::vector<std::pair<float,float>> Highway::exposedEdge(unsigned section,unsigned segment,V3 a,V3 b) const {
    const auto [lo,hi]=bounds(std::array{a,b});
    std::vector<std::pair<float,float>> covered;
    for (const auto crossing:nearby(lo,hi)) {
        if (crossing.road==section || !sharesSurface(section,segment,crossing.road,crossing.from)) continue;
        if (const auto interval=jsd::footprintInterval(a,b,footprint(sections_[crossing.road],crossing.from)))
            covered.push_back(*interval);
    }
    std::ranges::sort(covered);
    std::vector<std::pair<float,float>> exposed;
    float start=0.f;
    for (const auto& [first,last]:covered) {
        if (first-start>1.e-5f) exposed.emplace_back(start,first);
        start=std::max(start,last);
    }
    if (1.f-start>1.e-5f) exposed.emplace_back(start,1.f);
    return exposed;
}

bool Highway::hasBarrier(unsigned index,float distance,float side) const {
    const auto& spans=wallRanges_[index][side>0.f];
    const auto found=std::ranges::lower_bound(spans,distance,{},[](const auto& entry) { return entry.second; });
    return found!=spans.end() && distance>=found->first;
}

std::optional<HighwayContact> Highway::contact(V3 p,float tolerance) const {
    const auto found=cells_.find({cell(p.x),cell(p.z)});
    if (found==cells_.end()) return {};
    std::optional<HighwayContact> result;
    for (const auto& segment:found->second) {
        // A wheel may share a cell with many unrelated spans at an interchange.
        // Skip their edge reconstruction and triangle tests before touching the road.
        if (p.x<segment.minX || p.x>segment.maxX || p.z<segment.minZ || p.z>segment.maxZ) continue;
        const auto [road,from]=segment.span;
        const auto& link=sections_[road];
        const auto& a=link.stations[from];
        const auto& b=link.stations[from+1];
        const auto face=footprint(link,from);
        const auto area=[](V3 u,V3 v) { return u.x*v.z-u.z*v.x; };
        const auto weights=[&](unsigned j,unsigned k)->std::optional<std::array<float,3>> {
            const auto v=face[j]-face[0],w=face[k]-face[0],q=p-face[0];
            const auto base=area(v,w);
            if (std::abs(base)<1.e-7f) return {};
            const float u=area(q,w)/base,t=area(v,q)/base;
            const float rest=1.f-u-t;
            // Adjacent strips share their vertices, but rounding at a boundary
            // may otherwise make a wheel miss the deck on both sides.
            if (std::min({u,t,rest})<-.0002f) return {};
            return std::array{rest,u,t};
        };
        const std::array offset{link.edge(a,-1.f),link.edge(b,-1.f),link.edge(b,1.f),link.edge(a,1.f)};
        float t=0.f,lateral=0.f,height=0.f;
        if (const auto first=weights(1u,2u)) {
            t=(*first)[1]+(*first)[2];
            lateral=offset[0]*(*first)[0]+offset[1]*(*first)[1]+offset[2]*(*first)[2];
            height=face[0].y*(*first)[0]+face[1].y*(*first)[1]+face[2].y*(*first)[2];
        } else if (const auto second=weights(2u,3u)) {
            t=(*second)[1];
            lateral=offset[0]*(*second)[0]+offset[2]*(*second)[1]+offset[3]*(*second)[2];
            height=face[0].y*(*second)[0]+face[2].y*(*second)[1]+face[3].y*(*second)[2];
        } else continue;
        t=rf::clamp(t);
        if (link.stadiumBranch() && p.y>height+7.f && link.covered(rf::mix(a.distance,b.distance,t))) continue;
        if (p.y<height-tolerance || (result && result->height>=height)) continue;
        const auto right=rf::normalized(rf::mix(a.right,b.right,t));
        result=HighwayContact{height,rf::mix(a.distance,b.distance,t),lateral,
            rf::normalized(b.center-a.center),right,rf::normalized(rf::mix(a.normal,b.normal,t)),road};
    }
    return result;
}

float Highway::cutDistance(V3 p) const {
    // Clip only terrain at a portal or in a descending open approach. The
    // surface survey stays intact above the bore and below elevated spans.
    float value=36.f;
    if (p.z<500.f || p.z>3220.f || p.x<-3000.f || p.x>-1250.f) return value;
    const auto found=cells_.find({cell(p.x),cell(p.z)});
    if (found==cells_.end()) return value;
    for (const auto& segment:found->second) {
        const auto [road,from]=segment.span;
        const auto& section=sections_[road];
        if (!section.stadiumBranch()) continue;
        const auto& a=section.stations[from];
        const auto& b=section.stations[from+1];
        if (a.distance>=section.portalStart+6.f && b.distance<=section.portalEnd-6.f) continue;
        auto delta=b.center-a.center;
        delta.y=0.f;
        const float u=rf::dot(p-a.center,delta)/rf::dot(delta,delta);
        const float t=rf::clamp(u);
        const auto c=rf::mix(a.center,b.center,t);
        const float side=rf::dot(p-c,a.right)<0.f?-1.f:1.f;
        const float width=side*rf::mix(section.edge(a,side),section.edge(b,side),t);
        const float station=rf::mix(a.distance,b.distance,u);
        const float end=section.connector()?section.portalEnd-station:1.e6f;
        const float portal=std::min(station-section.portalStart,end)-.19f;
        const float wall=rf::flatDistance(p,c)-width-.13f;
        // Beyond an endpoint, cap against the flat portal plane. Do not
        // continue a semicircular hole into the adjoining street.
        const float cut=std::max({portal,wall,-station,station-section.length(),c.y-p.y-.22f});
        value=std::min(value,cut);
    }
    return value;
}

bool Highway::reserves(V3 p,float radius) const {
    for (int x=cell(p.x-radius);x<=cell(p.x+radius);++x)
        for (int z=cell(p.z-radius);z<=cell(p.z+radius);++z) {
            const auto found=cells_.find({x,z});
            if (found==cells_.end()) continue;
            for (const auto& segment:found->second) {
                const auto [road,from]=segment.span;
                const auto& section=sections_[road];
                const auto& a=section.stations[from];
                const auto& b=section.stations[from+1];
                if (section.covered(a.distance) && section.covered(b.distance)) continue;
                const V3 v{b.center.x-a.center.x,0,b.center.z-a.center.z},
                    d{p.x-a.center.x,0,p.z-a.center.z};
                const float t=rf::clamp(rf::dot(d,v)/rf::dot(v,v));
                const float side=rf::dot(d,a.right)<0.f?-1.f:1.f;
                const float edge=side*rf::mix(section.edge(a,side),section.edge(b,side),t);
                if (rf::flatDistance(p,a.center+v*t)<edge+radius+2.f)
                    return true;
            }
        }
    return false;
}

std::optional<std::pair<V3,V3>> Highway::recovery(V3 position,V3 heading) const {
    const auto hit=contact(position);
    if (!hit || position.y-hit->height>3.5f) return {};
    const auto& road=sections_[hit->section];
    const auto station=road.at(hit->distance);
    if (!road.mainline()) {
        const float lane=road.nearestLinkLane(hit->offset);
        return std::pair{station.at(lane),hit->direction*(road.entrance?1.f:-1.f)};
    }
    const float side=std::abs(hit->offset)>1.f?std::copysign(1.f,hit->offset):
        rf::dot(heading,hit->direction)<0.f?1.f:-1.f;
    const unsigned count=std::abs(road.edge(station,side))>=laneCenter(lanesPerDirection-1u)+rampClearance?
        lanesPerDirection:lanesPerDirection-1u;
    const unsigned lane=unsigned(std::clamp(int((std::abs(hit->offset)-innerLaneEdge)/laneWidth),0,int(count)-1));
    return std::pair{station.at(side*laneCenter(lane)),hit->direction*travelSign(side)};
}

} // namespace relay
