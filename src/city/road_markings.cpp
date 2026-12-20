#include "road_markings.hpp"
#include "road_rules.hpp"
#include "city_layout.hpp"
#include <algorithm>
#include <cmath>

namespace relay {
bool markingAreaFits(const CityLayout& city,unsigned street,float start,float end,float left,float right) {
    const auto& road=city.streets()[street];
    if (std::min(start,end)<0.f || std::max(start,end)>road.length ||
        std::max(std::abs(left),std::abs(right))>road.halfWidth-.07f) return false;
    const int along=std::max(2,int(std::ceil(std::abs(end-start)/1.1f)));
    const int across=std::max(2,int(std::ceil(std::abs(right-left)/1.1f)));
    for (int i=0;i<=along;++i)
        for (int j=0;j<=across;++j)
            if (!city.markingFits(street,road.at(rf::mix(start,end,float(i)/float(along)),rf::mix(left,right,float(j)/float(across)))))
                return false;
    return true;
}

namespace {
bool incoming(const CityStreet& road,bool first) {
    return !road.travelDirection() || (first?road.travelDirection()<0:road.travelDirection()>0);
}

bool paintContinues(const CityLayout& city,const CityJunction& node,unsigned junction) {
    const auto& a=city.streets()[node.streets[0]];
    const auto& b=city.streets()[node.streets[1]];
    if (a.circleRadius>0.f && b.circleRadius>0.f) return true;
    const auto broad=[](const CityStreet& road) { return road.kind==StreetKind::Avenue || road.kind==StreetKind::Bridge; };
    if (a.rampDirection || b.rampDirection || a.kind==StreetKind::Drag || b.kind==StreetKind::Drag ||
        broad(a)!=broad(b) || (a.kind==StreetKind::Orchard)!=(b.kind==StreetKind::Orchard) ||
        a.lanesPerDirection()!=b.lanesPerDirection()) return false;
    const float mouth=node.radius+.68f;
    const auto heading=[&](const CityStreet& road) {
        const bool first=road.junctions[0]==junction;
        const float station=first?mouth:road.length-mouth;
        return road.heading(station,first);
    };
    const auto fits=[&](const CityStreet& road) {
        const bool first=road.junctions[0]==junction;
        const auto& end=city.junctions()[road.junctions[first?1u:0u]];
        if (road.length<mouth+end.radius+2.f) return false;
        const float start=first?mouth:road.length-mouth;
        const float edge=broad(road) || road.kind==StreetKind::Orchard?
            float(road.lanesPerDirection())*road.laneWidth()+.18f:.065f;
        return road.circuitWeight(start)<.68f &&
            markingAreaFits(city,unsigned(&road-city.streets().data()),start,start,-edge,edge);
    };
    return rf::dot(heading(a),heading(b))<-.55f && fits(a) && fits(b);
}

ApproachMarkings buildApproach(const CityLayout& city,unsigned street,bool first,V3 arterial) {
    const auto& road=city.streets()[street];
    const auto& node=city.junctions()[road.junctions[first?0:1]];
    const auto& other=city.junctions()[road.junctions[first?1:0]];
    ApproachMarkings mark;
    mark.start=node.radius+.68f;
    if (node.streets.size()<3) return mark;
    if (road.length<node.radius+other.radius+4.f) return mark;
    const float limit=std::min({node.radius+13.f,road.length-other.radius-1.2f,road.length*.5f-.35f});
    const auto fits=[&](float start,float end,float left,float right) {
        return end<=limit && markingAreaFits(city,street,first?start:road.length-start,first?end:road.length-end,
                                             first?-left:left,first?-right:right);
    };
    const bool zebra=city.landUse(node.position)!=LandUse::Orchard;
    const float half=road.halfWidth-.52f,travel=float(road.lanesPerDirection())*road.laneWidth();
    const float stopLeft=road.travelDirection()?-.5f*travel+.10f:.31f;
    const float stopRight=road.travelDirection()?.5f*travel-.10f:travel-.09f;
    const bool needsSignal=incoming(road,first);
    const float depth=road.lanesPerDirection()>1?2.56f:2.02f;
    for (float d=mark.start;zebra && d+depth+1.24f+ApproachMarkings::barWidth<=limit;d+=.70f) {
        const float stop=d+depth+1.24f;
        if (fits(d,d+depth,-half,half) && (!needsSignal || fits(stop,stop+ApproachMarkings::barWidth,stopLeft,stopRight))) {
            mark.crossing=d;
            mark.depth=depth;
            if (needsSignal) mark.stop=stop;
            break;
        }
    }
    if (needsSignal && mark.stop==0.f) {
        for (float d=mark.start+1.26f;d+ApproachMarkings::barWidth<=limit;d+=.70f) {
            if (!fits(d,d+ApproachMarkings::barWidth,stopLeft,stopRight)) continue;
            mark.stop=d;
            break;
        }
    }
    if (mark.crossing>0.f) mark.start=mark.crossing+mark.depth+.37f;
    if (mark.stop>0.f) mark.start=mark.stop+ApproachMarkings::barWidth+.08f;
    const float mouth=mark.crossing>0.f?mark.crossing:node.radius+1.04f;
    const auto direction=road.heading(first?mouth:road.length-mouth,first);
    mark.alternate=std::abs(rf::dot(arterial,direction))<.64f;
    if (!needsSignal || mark.stop==0.f) return mark;

    const float setback=std::clamp(road.sidewalk*.64f,.78f,1.81f);
    if (setback<.73f) return mark;
    const auto side=rf::normalized(rf::cross(V3{0,1,0},direction));
    const V3 clearance{0,1.26f,0};
    const auto placeSignal=[&](float offset,float height,float arm) {
        for (const float distance:{node.radius+1.85f,node.radius+4.3f,node.radius+6.4f,mark.stop-.75f}) {
            if (distance>=mark.stop-.3f) continue;
            const float station=first?distance:road.length-distance;
            const float lateral=first?-offset:offset;
            auto base=road.at(station,lateral);
            if (city.roadClearance(base)<.69f || city.waterDistance(base.x,base.z)<1.7f ||
                city.occupiesGarage(base,.5f)) continue;
            if (std::any_of(city.fuelSites().begin(),city.fuelSites().end(),[&](const auto& fuel) {
                return !fuel.name.empty() && fuel.occupies(base,.5f);
            })) continue;
            base.y=city.streetElevation(road,station,lateral);
            const auto mast=base+V3{0,height,0};
            const auto head=mast-side*arm-V3{0,.33f,0};
            if (city.highway().contact(mast+clearance,0.f) ||
                city.highway().contact(head+clearance,0.f)) continue;
            mark.signalled=true;
            mark.signalStation=distance;
            mark.signalOffset=offset;
            mark.signalHeight=height;
            mark.signalArm=arm;
            return true;
        }
        return false;
    };
    const float offset=road.halfWidth+setback;
    if (placeSignal(offset,road.lanesPerDirection()>1?6.05f:5.6f,road.halfWidth*.68f+setback))
        return mark;
    if (placeSignal(offset,3.90f,0.f)) return mark;
    if (placeSignal(-offset,3.95f,0.f)) return mark;
    for (float extra:{.65f,1.4f,2.4f})
        if (placeSignal(offset+extra,4.05f,0.f) || placeSignal(-offset-extra,4.05f,0.f)) break;
    return mark;
}

// Where overlapping arms leave no independent verge, span the lane from a
// shared corner support. Never plant a new pedestal in a live carriageway.
void spanSignal(const CityStreet& road,const CityJunction& node,ApproachMarkings& mark) {
    if (!mark.stop) mark.stop=std::min(node.radius+1.75f,road.length*.70f);
    mark.start=mark.stop+ApproachMarkings::barWidth+.10f;
    mark.signalStation=mark.stop-.95f;
    mark.signalHeight=5.86f;
    mark.signalOffset=road.halfWidth+.95f;
    const float lane=road.travelDirection()?0.f:road.laneWidth()*float(road.lanesPerDirection())*.5f;
    mark.signalArm=mark.signalOffset-lane;
    mark.suspended=mark.signalled=true;
}

void laneArrows(const CityLayout& city,unsigned index,unsigned entry,ApproachMarkings& mark) {
    const auto& road=city.streets()[entry];
    const bool forward=road.junctions[1]==index;
    const auto incoming=road.heading(forward?road.length:0.f,forward);
    const auto right=rf::cross(incoming,V3{0,1,0});
    const auto lanes=road.lanesPerDirection();
    for (auto s:city.junctions()[index].streets) {
        const auto& branch=city.streets()[s];
        const bool departs=branch.junctions[0]==index;
        if (s==entry || branch.access!=CityStreet::AirportAccess::Public ||
            (branch.travelDirection() && departs!=(branch.travelDirection()>0))) continue;
        const auto out=branch.heading(departs?0.f:branch.length,departs);
        const float turn=std::atan2(rf::dot(right,out),rf::dot(incoming,out));
        if (std::abs(turn)<.32f) {
            for (unsigned i=0;i<lanes;++i) mark.movements[i]|=2u;
        } else if (turn<0.f) mark.movements[0]|=1u;
        else mark.movements[lanes-1]|=4u;
    }
}
}

std::vector<std::array<ApproachMarkings,2>> buildApproachMarkings(const CityLayout& city) {
    std::vector<std::array<ApproachMarkings,2>> markings(city.streets().size());
    for (unsigned index=0;index<city.junctions().size();++index) {
        const auto& node=city.junctions()[index];
        const bool continues=node.streets.size()==2u && paintContinues(city,node,index);
        for (const auto street:node.streets) {
            const bool first=city.streets()[street].junctions[0]==index;
            auto& mark=markings[street][first?0:1];
            mark.start=node.radius+.68f;
            mark.continues=continues;
        }
        if (node.streets.size()<3 || node.motorwayFork) continue;
        const auto arterial=std::max_element(node.streets.begin(),node.streets.end(),[&](unsigned a,unsigned b) {
            return city.streets()[a].halfWidth<city.streets()[b].halfWidth;
        });
        const auto& main=city.streets()[*arterial];
        const float density=city.urbanDensity(node.position);
        const bool ramp=std::any_of(node.streets.begin(),node.streets.end(),[&](unsigned street) {
            return city.streets()[street].rampDirection!=0;
        });
        const auto arterialArms=std::count_if(node.streets.begin(),node.streets.end(),[&](unsigned street) {
            return city.streets()[street].lanesPerDirection()>1u;
        });
        const bool mandatory=node.streets.size()>=4u;
        const bool requestLights=mandatory || (node.islandRadius==0.f &&
            ((main.halfWidth>=6.9f && density>=.47f) || (ramp && main.halfWidth>=7.1f) ||
             (density>=.37f && arterialArms>=2)));
        const bool overnightFlash=node.streets.size()<=4u && !node.islandRadius && !ramp && density<.50f && arterialArms<=2 && main.halfWidth<13.35f;
        std::vector<ApproachMarkings*> entries;
        std::vector<V3> directions;
        bool complete=requestLights;
        for (const auto street:node.streets) {
            const auto& road=city.streets()[street];
            const bool first=road.junctions[0]==index;
            auto& mark=markings[street][first?0:1];
            mark=buildApproach(city,street,first,main.direction);
            if (!incoming(road,first)) continue;
            if (requestLights && !mark.signalled) spanSignal(road,node,mark);
            if (!mark.signalled) complete=false;
            if (node.islandRadius>0.f && !mark.stop) {
                mark.stop=std::min(node.radius+1.5f,road.length*.67f);
                mark.start=mark.stop+.64f;
            }
            laneArrows(city,index,street,mark);
            entries.push_back(&mark);
            directions.push_back(road.heading(first?0.f:road.length,first));
        }
        // Pair only opposed arms. An extra fifth or sixth approach cannot be
        // assigned the same green as an adjacent one by a single dot threshold.
        std::vector<bool> assigned(entries.size());
        unsigned groups=0;
        for (unsigned i=0;i<entries.size();++i) if (!assigned[i]) {
            int best=-1;
            float alignment=-.80f;
            for (unsigned j=i+1;j<entries.size();++j) if (!assigned[j]) {
                const float dot=rf::dot(directions[i],directions[j]);
                if (dot<alignment) { best=int(j); alignment=dot; }
            }
            entries[i]->stage=groups;
            if (best>=0 && (groups>0 || entries.size()>2u)) {
                assigned[unsigned(best)]=true;
                entries[unsigned(best)]->stage=groups;
            }
            ++groups;
        }
        // An uncontrolled through road retains priority. The give-way
        // markings, roadside triangles and traffic all use the same rule.
        unsigned priority=0;
        for (auto id:node.streets) priority=std::max(priority,streetApproachPriority(city.streets()[id]));
        // Equal-class streets used to leave the minor arm of a skewed T
        // unsigned. Reserve the best through alignment and mark the side arm.
        unsigned sideArm=~0u;
        if (!complete && !node.islandRadius && node.streets.size()==3u && entries.size()==3u &&
            priority>0u && priority<4u && std::ranges::all_of(node.streets,[&](unsigned id) {
                return streetApproachPriority(city.streets()[id])==priority;
            })) {
            float best=1.f,sharpest=-1.f;
            unsigned branch=~0u;
            for (unsigned i=0;i<3;++i) {
                const auto j=(i+1)%3,k=(i+2)%3;
                const float dot=rf::dot(directions[j],directions[k]);
                sharpest=std::max(sharpest,dot);
                const bool continuous=city.streets()[node.streets[j]].name==city.streets()[node.streets[k]].name;
                const float score=dot-(continuous && dot<-.65f?.15f:0.f);
                if (score<best) { best=score; branch=node.streets[i]; }
            }
            if (sharpest>.50f || best<-.90f) sideArm=branch;
        }
        for (const auto street:node.streets) {
            const auto& road=city.streets()[street];
            const bool first=road.junctions[0]==index;
            if (!incoming(road,first)) continue;
            auto* mark=&markings[street][first?0:1];
            mark->signalled=complete && groups>=2u;
            mark->suspended&=mark->signalled;
            mark->stageCount=std::max(2u,groups);
            mark->alternate=mark->stage!=0;
            mark->overnightFlash=overnightFlash && groups==2u && mark->signalled;
            mark->giveWay=!mark->signalled && (node.islandRadius>0.f || street==sideArm || streetApproachPriority(road)<priority);
            if (mark->giveWay && mark->stop>0.f) mark->start=mark->stop+.66f;
            if (!mark->giveWay && !mark->signalled) {
                mark->stop=0.f;
                mark->start=mark->crossing>0.f?mark->crossing+mark->depth+.37f:node.radius+.68f;
            }
        }
    }
    return markings;
}

const ApproachMarkings& approachMarkings(const CityLayout& city,unsigned street,bool first) {
    return city.roadMarkings(street,first);
}

} // namespace relay
