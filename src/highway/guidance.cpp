#include "highway_guidance.hpp"
#include <cmath>

namespace relay {
// The street end of an on-ramp gets a small direction panel on the
// outside of the right-hand barrier. Keep the entire fixture off the
// shared deck, even where an entrance curves back alongside the trunk.
std::optional<MotorwayEntryBoard> motorwayEntryBoard(const Highway& highway,unsigned section,float station) {
    const auto& ramp=highway.sections()[section];
    if (!ramp.entryRamp() || station<6.f || station>std::min(57.f,ramp.length()*.38f) ||
        station+2.f>=ramp.stations[ramp.levelStart].distance) return {};
    for (float bias:{-2.f,0.f,2.f})
        if (!highway.hasBarrier(section,station+bias,-1.f)) return {};
    const auto at=ramp.at(station);
    const V3 up{0,1,0},normal=rf::cross(up,at.right);
    const auto foot=at.at(ramp.edge(at,-1.f)-Highway::barrierCenterOffset);
    const auto center=foot+up*2.83f-at.right*1.03f+normal*.133f;
    for (float dx:{-.5f,0.f,.5f}) for (float depth:{0.f,1.3f}) {
        const auto corner=center+at.right*(MotorwayEntryBoard::width*dx)+normal*depth;
        const auto deck=highway.contact(corner+up*1.85f,0.f);
        if (deck && deck->section!=section && deck->height>foot.y-.25f) return {};
    }
    return MotorwayEntryBoard{foot,center,normal};
}

bool atMotorwayEntry(const Highway& highway,unsigned host,float station,float side) {
    const auto& road=highway.sections()[host];
    if (!road.mainline() && !road.regionalLink()) return false;
    for (const auto& ramp:highway.sections()) {
        if (ramp.mainline() || !ramp.entrance || ramp.mergeHighway!=host || ramp.mergeSide!=side) continue;
        const float delta=station-ramp.mergeDistance;
        const float offset=road.ring()?std::remainder(delta,road.length()):delta;
        // The two decks can overlap for tens of metres after the
        // parapets diverge. Protect the whole throat, not just the gap.
        if (offset>=std::min(0.f,ramp.mergeGapStart)-12.f &&
            offset<=std::max(0.f,ramp.mergeGapEnd)+12.f) return true;
    }
    return false;
}

std::vector<MotorwayLaneArrow> motorwayLaneArrows(const Highway& highway) {
    struct Mouth { unsigned host,lanes; float distance,side; bool entering; };
    std::vector<Mouth> mouths;
    for (const auto& ramp:highway.sections()) {
        if (ramp.mainline()) continue;
        if (!ramp.mergeTerminal)
            mouths.push_back({ramp.mergeHighway,ramp.lanes(),ramp.mergeDistance,ramp.mergeSide,ramp.entrance});
        if (ramp.connector() && !ramp.sourceTerminal)
            mouths.push_back({ramp.sourceHighway,ramp.lanes(),ramp.sourceMergeDistance,ramp.sourceMergeSide,false});
    }

    // Adjacent entrances and exits often share a weaving lane. Treat
    // that pavement as one lane rather than painting two opposing arrows.
    using Direction=MotorwayLaneArrow::Direction;
    std::vector<MotorwayLaneArrow> result;
    for (const auto& mouth:mouths) {
        const auto& road=highway.sections()[mouth.host];
        const float reach=Highway::accelerationLength(mouth.host),travel=Highway::travelSign(mouth.side);
        const auto delta=[&](float d){ return road.ring()?std::remainder(d,road.length()):d; };
        for (const float fraction:{.20f,.52f,.87f}) {
            const float s=road.station(mouth.distance+travel*reach*fraction*(mouth.entering?1.f:-1.f));
            if (!road.ring() && std::min(s,road.length()-s)<Highway::terminalTaperLength) continue;
            const float width=road.at(s).auxiliary(mouth.side);
            for (unsigned lane=0;lane<mouth.lanes;++lane) {
                if (width<Highway::auxiliaryLaneWidth*(float(lane)+.98f)) continue;
                if (std::ranges::any_of(result,[&](const auto& mark) {
                    return mark.section==mouth.host && mark.side==mouth.side && mark.lane==lane &&
                        std::abs(delta(s-mark.station))<14.f;
                })) continue;
                bool joins=false,leaves=false;
                for (const auto& other:mouths) {
                    if (other.host!=mouth.host || other.side!=mouth.side || lane>=other.lanes) continue;
                    const float along=delta(s-other.distance)*travel*(other.entering?1.f:-1.f);
                    if (along< -Highway::mouthBlendLength || along>reach) continue;
                    joins|=other.entering;
                    leaves|=!other.entering;
                }
                Direction direction=Direction::Continue;
                if (joins && !leaves && fraction>.3f) direction=Direction::Merge;
                if (!joins && leaves && !atMotorwayEntry(highway,mouth.host,s,mouth.side)) direction=Direction::Depart;
                result.push_back({mouth.host,lane,s,mouth.side,direction});
            }
        }
    }
    return result;
}

float departureOpening(const HighwaySection& r) {
    if (r.sourceTerminal) return r.sourceMergeDistance;
    if (r.connector())
        return r.sourceMergeDistance+(r.sourceMergeSide<0.f?r.sourceGapStart:r.sourceGapEnd);
    return r.mergeDistance+(r.mergeSide<0.f?r.mergeGapStart:r.mergeGapEnd);
}

std::vector<MotorwayWarning> motorwayWarnings(const Highway& highway) {
    std::vector<MotorwayWarning> result;
    const auto& roads=highway.sections();
    for (unsigned exit=0;exit<roads.size();++exit) {
        const auto& ramp=roads[exit];
        if (!ramp.hasDeparture()) continue;
        const auto host=ramp.connector()?ramp.sourceHighway:ramp.mergeHighway;
        const auto& road=roads[host];
        const float side=ramp.connector()?ramp.sourceMergeSide:ramp.mergeSide;
        const float direction=Highway::travelSign(side);
        const float split=departureOpening(ramp);
        for (const unsigned metres:{1000u,500u,200u}) {
            const float s=split-direction*float(metres);
            if (road.ring() || (s>=0.f && s<=road.length())) {
                result.push_back({exit,host,metres,road.station(s),side});
                continue;
            }
            if (road.regionalLink()) {
                const auto& upstream=roads[road.sourceHighway];
                const float prior=road.sourceMergeDistance+Highway::travelSign(road.sourceMergeSide)*s;
                if (upstream.ring() || (prior>=0.f && prior<=upstream.length()))
                    result.push_back({exit,road.sourceHighway,metres,upstream.station(prior),road.sourceMergeSide,host});
                continue;
            }
            // Follow BOTH incoming links backwards. Only continue via a
            // connector that enters this carriageway upstream of the exit.
            for (unsigned j=0;j<roads.size();++j) {
                const auto& link=roads[j];
                if (!link.connector() || link.mergeHighway!=host || link.mergeSide!=side) continue;
                const float along=(split-link.mergeDistance)*direction;
                if (along<0.f || along>float(metres)) continue;
                const float remaining=float(metres)-along;
                if (remaining<link.length()) {
                    result.push_back({exit,j,metres,link.length()-remaining,-1.f,j});
                } else {
                    const auto& upstream=roads[link.sourceHighway];
                    const float prior=link.sourceMergeDistance-
                        Highway::travelSign(link.sourceMergeSide)*(remaining-link.length());
                    if (upstream.ring() || (prior>=0.f && prior<=upstream.length()))
                        result.push_back({exit,link.sourceHighway,metres,upstream.station(prior),link.sourceMergeSide,j});
                }
            }
        }
    }
    return result;
}

std::vector<MotorwayDistances> motorwayDistances(const Highway& highway) {
    const auto& roads=highway.sections();
    std::vector<MotorwayDistances> result;
    for (unsigned host=0;host<roads.size();++host) {
        const auto& road=roads[host];
        if (!road.mainline()) continue;
        for (float side:{-1.f,1.f}) {
            const float travel=Highway::travelSign(side);
            // Work in the order the driver encounters the openings, including
            // motorway-to-motorway forks. Never skip a nearer exit to fill a row.
            std::vector<std::pair<float,unsigned>> splits;
            for (unsigned n=0;n<roads.size();++n) {
                const auto& ramp=roads[n];
                if (!ramp.hasDeparture()) continue;
                if ((ramp.connector()?ramp.sourceHighway:ramp.mergeHighway)!=host ||
                    (ramp.connector()?ramp.sourceMergeSide:ramp.mergeSide)!=side) continue;
                const float along=departureOpening(ramp);
                splits.emplace_back(road.station(travel>0.f?along:road.length()-along),n);
            }
            if (splits.size()<2u) continue;
            std::ranges::sort(splits);
            const auto count=splits.size();
            if (road.ring()) for (unsigned i=0;i<2;++i)
                splits.emplace_back(splits[i].first+road.length(),splits[i].second);
            float last=-1000.f;
            for (float distance=195.f;distance<road.length()-160.f;distance+=25.f) {
                if (distance-last<715.f) continue;
                const auto next=std::ranges::upper_bound(splits,distance,{},&std::pair<float,unsigned>::first);
                if (splits.end()-next<2 || next->first-distance<165.f) continue;
                const float station=travel>0.f?distance:road.length()-distance;
                if (!highway.hasBarrier(host,station,side) || atMotorwayEntry(highway,host,station,side)) continue;
                // Keep clear of the confirmation, countdown and gantry locations.
                const bool busy=std::ranges::any_of(std::span(splits).first(count),[&](const auto& split) {
                    const float gap=split.first-distance;
                    for (float lead:{0.f,65.f,200.f,500.f,1000.f}) {
                        const float delta=gap-lead;
                        if (std::abs(road.ring()?std::remainder(delta,road.length()):delta)<42.f) return true;
                    }
                    return false;
                });
                if (busy) continue;
                result.push_back({host,station,side,{next->second,next[1].second},
                    {next->first-distance,next[1].first-distance}});
                last=distance;
            }
        }
    }
    return result;
}
} // namespace relay
