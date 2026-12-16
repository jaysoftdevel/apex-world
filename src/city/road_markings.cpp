#include "road_markings.hpp"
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
    const float stopLeft=road.rampDirection?-.5f*travel+.10f:.31f;
    const float stopRight=road.rampDirection?.5f*travel-.10f:travel-.09f;
    const bool needsSignal=incoming(road,first);
    const float depth=road.lanesPerDirection()>1?2.56f:2.02f;
    for (float d=mark.start;zebra && d+depth+1.52f<=limit;d+=.70f) {
        const float stop=d+depth+1.24f;
        if (fits(d,d+depth,-half,half) && (!needsSignal || fits(stop,stop+.29f,stopLeft,stopRight))) {
            mark.crossing=d;
            mark.depth=depth;
            if (needsSignal) mark.stop=stop;
            break;
        }
    }
    if (needsSignal && mark.stop==0.f) {
        for (float d=mark.start+1.26f;d+.29f<=limit;d+=.70f) {
            if (!fits(d,d+.29f,stopLeft,stopRight)) continue;
            mark.stop=d;
            break;
        }
    }
    if (mark.crossing>0.f) mark.start=mark.crossing+mark.depth+.37f;
    if (mark.stop>0.f) mark.start=mark.stop+.37f;
    const float mouth=mark.crossing>0.f?mark.crossing:node.radius+1.04f;
    const auto direction=road.heading(first?mouth:road.length-mouth,first);
    mark.alternate=std::abs(rf::dot(arterial,direction))<.64f;
    if (!needsSignal || mark.stop==0.f) return mark;

    const float setback=std::min(1.81f,road.sidewalk*.64f);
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
    if (road.lanesPerDirection()==1) {
        if (placeSignal(offset,3.8f,0.f)) return mark;
        placeSignal(-offset,3.95f,0.f);
    }
    return mark;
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
        const bool busyCrossroad=node.streets.size()>=4 && (main.halfWidth>=8.25f || density>=.48f);
        const bool urbanJunction=main.halfWidth>=6.9f && density>=.47f;
        const bool rampJunction=ramp && (main.halfWidth>=7.1f || node.streets.size()>=4);
        const bool neighborhoodCrossing=density>0.f && node.streets.size()>=4 && main.halfWidth>=7.25f;
        const bool collectorJunction=density>=.37f && arterialArms>=2;
        if (!busyCrossroad && !urbanJunction && !rampJunction && !neighborhoodCrossing && !collectorJunction) continue;
        // Arterial crossings, ramp access and the busiest pedestrian areas retain all phases overnight.
        const bool overnightFlash=!ramp && density<.50f && node.streets.size()<=4 &&
            arterialArms<=2 && main.halfWidth<13.35f;

        // Install both phases as a unit. A stop line without a signal or a
        // green approach facing an uncontrolled entry is unsafe.
        std::vector<ApproachMarkings> arms;
        std::array<bool,2> phases{};
        bool complete=true;
        for (const auto street:node.streets) {
            const auto& road=city.streets()[street];
            const bool first=road.junctions[0]==index;
            auto mark=buildApproach(city,street,first,main.direction);
            if (incoming(road,first) && !mark.signalled) {
                complete=false;
                break;
            }
            if (mark.signalled) {
                phases[mark.alternate]=true;
                mark.overnightFlash=overnightFlash;
            }
            arms.push_back(mark);
        }
        if (!complete || !phases[0] || !phases[1]) continue;
        for (unsigned arm=0;arm<arms.size();++arm) {
            const auto street=node.streets[arm];
            const bool first=city.streets()[street].junctions[0]==index;
            markings[street][first?0:1]=arms[arm];
        }
    }
    return markings;
}

const ApproachMarkings& approachMarkings(const CityLayout& city,unsigned street,bool first) {
    return city.roadMarkings(street,first);
}

} // namespace relay
