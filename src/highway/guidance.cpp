#include "highway_guidance.hpp"
#include <cmath>

namespace relay {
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
        if (ramp.mainline() || (ramp.entrance && !ramp.connector())) continue;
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
            const float interval=road.ring()?1700.f:1200.f;
            for (float s=330.f;s<road.length()-1200.f;s+=interval) {
                // Pick the clearest point away from a merge or another countdown.
                for (float shift:{0.f,65.f,-65.f,132.f,-132.f,197.f,-197.f,256.f,-256.f}) {
                    float station=travel>0.f?s+shift:road.length()-s-shift;
                    if (!highway.hasBarrier(host,station,side)) continue;
                    bool busy=false;
                    std::vector<std::pair<float,unsigned>> candidates;
                    for (unsigned n=0;n<roads.size();++n) {
                        const auto& q=roads[n];
                        if (q.mainline() || (q.entrance && !q.connector())) continue;
                        const auto index=q.connector()?q.sourceHighway:q.mergeHighway;
                        if (host!=index || side!=(q.connector()?q.sourceMergeSide:q.mergeSide)) continue;
                        float ahead=(departureOpening(q)-station)*travel;
                        if (road.ring() && ahead<0.f) ahead+=road.length();
                        for (float d:{0.f,65.f,200.f,500.f,1000.f}) if (std::abs(ahead-d)<52.f) busy=true;
                        if (ahead>950.f && !q.connector()) candidates.emplace_back(ahead,n);
                    }
                    if (busy || candidates.size()<2u) continue;
                    std::ranges::sort(candidates);
                    const auto closest=[&](float goal,float minimum,float maximum) {
                        unsigned chosen=~0u;
                        float score=1.e7f;
                        for (unsigned i=0;i<candidates.size();++i) {
                            const float d=candidates[i].first;
                            if (d>=minimum && d<maximum && std::abs(d-goal)<score) {
                                chosen=i;
                                score=std::abs(d-goal);
                            }
                        }
                        return chosen;
                    };
                    const unsigned far=closest(road.ring()?8300.f:2900.f,road.ring()?5200.f:1850.f,road.length());
                    if (far==~0u) continue;
                    const unsigned mid=closest(road.ring()?3450.f:1450.f,950.f,candidates[far].first-490.f);
                    if (mid==~0u) continue;
                    result.push_back({host,station,side,{candidates[mid].second,candidates[far].second},
                        {candidates[mid].first,candidates[far].first}});
                    break;
                }
            }
        }
    }
    return result;
}
} // namespace relay
