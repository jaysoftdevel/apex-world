#include "city_layout.hpp"
#include "navigation.hpp"

#include <cmath>
#include <stdexcept>

namespace relay {

void Track::buildMotorwayCourse(unsigned section) {
    motorway_=section;
    const auto& road=cityLayout().highway().sections()[section];
    const bool staged=trackInfo(venue_).type==EventType::Staging;
    const bool reverse=venue_==Venue::InnerBeltwayCircuit || venue_==Venue::NorthLinkSprint;
    const float travel=reverse?-1.f:1.f;
    const float start=road.length()*(closed()?(reverse?.69f:.16f):section==0u?.62f:staged?.34f:reverse?.76f:.24f);
    const float finish=closed()?road.length():staged?(section==0u?402.336f:804.672f):road.length()*.58f;
    const float laneCenter=-travel*Highway::laneCenter(1u);
    halfWidth_=.5f*Highway::lanesPerDirection*Highway::laneWidth-.12f;
    const float runStart=closed()?0.f:-64.f;
    const float runEnd=closed()?finish:finish+(staged?425.f:135.f);
    const auto append=[&](float at) {
        const auto point=road.at(road.station(start+travel*at)).at(laneCenter);
        if (!points_.empty()) length_+=rf::flatDistance(points_.back().position,point);
        points_.push_back({point,{},{},length_});
    };
    append(runStart);
    const auto sample=[&](float first,float last,bool includeEnd=true) {
        const int steps=std::max(1,int(std::ceil((last-first)/2.4f)));
        for (int i=1;i<steps+int(includeEnd);++i) append(rf::mix(first,last,float(i)/float(steps)));
    };
    if (!closed()) sample(runStart,0.f);
    const float startingDistance=length_;
    gates_.push_back({0.f,halfWidth_});
    const int sectors=staged?1:std::max(2,int(std::ceil(finish/425.f)));
    for (int sector=1;sector<=sectors;++sector) {
        const float from=finish*float(sector-1)/float(sectors);
        const float to=finish*float(sector)/float(sectors);
        sample(from,to,!closed() || sector<sectors);
        if (sector<sectors) gates_.push_back({length_-startingDistance,halfWidth_});
    }
    if (closed()) {
        length_+=rf::flatDistance(points_.back().position,points_.front().position);
    } else {
        const float raceDistance=length_-startingDistance;
        sample(finish,runEnd);
        length_=staged?finish:raceDistance;
        for (auto& point:points_) point.s-=startingDistance;
    }
}

void Track::buildMixedCourse() {
    motorway_=0u;
    const auto& city=cityLayout();
    const auto& roads=city.highway().sections();
    const auto& ring=roads.front();
    unsigned entrance=0,exit=0;
    float best=std::numeric_limits<float>::max();
    const float district=venue_==Venue::NorthfieldsInterchangeCircuit?.87f:venue_==Venue::MarketToMeadowSprint?.38f:
        venue_==Venue::HarborInterchangeCircuit?.17f:.59f;
    const auto reference=ring.at(ring.length()*district).center;
    for (unsigned index=0;index<roads.size();++index) {
        const auto& ramp=roads[index];
        if (ramp.mainline() || !ramp.entrance || ramp.connector() || ramp.mergeHighway!=0u || ramp.mergeSide>=0.f)
            continue;
        const float distance=rf::flatDistance(reference,ramp.stations.front().center);
        if (distance<best) {
            entrance=index;
            best=distance;
        }
    }
    best=std::numeric_limits<float>::max();
    for (unsigned index=0;index<roads.size();++index) {
        const auto& ramp=roads[index];
        if (ramp.mainline() || ramp.entrance || ramp.connector() || ramp.mergeHighway!=0u || ramp.mergeSide>=0.f)
            continue;
        const float run=ring.station(ramp.mergeDistance-roads[entrance].mergeDistance);
        if (run<1120.f) continue;
        const float distance=std::abs(run-(closed()?1820.f:2350.f));
        if (distance<best) {
            exit=index;
            best=distance;
        }
    }
    if (!entrance || !exit) throw std::logic_error("A mixed motorway course is missing its access ramps");
    const auto path=motorwayRacePath(city,entrance,exit,closed());
    if (path.size()<2) throw std::logic_error("A mixed motorway course has no driveline");
    halfWidth_=4.f;
    for (const auto point:path) {
        if (!points_.empty()) {
            const float distance=rf::flatDistance(points_.back().position,point);
            if (distance<.018f) continue;
            length_+=distance;
        }
        points_.push_back({point,{},{},length_});
    }
    if (closed()) {
        if (rf::flatDistance(points_.back().position,points_.front().position)<.20f) points_.pop_back();
        length_=points_.back().s+rf::flatDistance(points_.front().position,points_.back().position);
    } else {
        constexpr float assemblyRun=38.f;
        const float finish=length_-14.f;
        for (auto& point:points_) point.s-=assemblyRun;
        length_=finish-assemblyRun;
    }
    const int sectors=std::max(2,int(std::ceil(length_/240.f)));
    for (int sector=0;sector<sectors;++sector)
        gates_.push_back({length_*float(sector)/float(sectors),halfWidth_});
}

} // namespace relay
