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

ApproachMarkings approachMarkings(const CityLayout& city,unsigned street,bool first) {
    const auto& road=city.streets()[street];
    const auto& node=city.junctions()[road.junctions[first?0:1]];
    const auto& other=city.junctions()[road.junctions[first?1:0]];
    ApproachMarkings mark;
    mark.start=node.radius+.68f;
    if (node.streets.size()<3) return mark;
    const auto main=std::max_element(node.streets.begin(),node.streets.end(),[&](unsigned a,unsigned b) {
        return city.streets()[a].halfWidth<city.streets()[b].halfWidth;
    });
    mark.signalled=node.streets.size()>=4 || city.streets()[*main].halfWidth>=9.5f;
    const float minimumLength=node.radius+other.radius+4.f;
    if (road.length<minimumLength) mark.signalled=false;
    const float limit=std::min({node.radius+13.f,road.length-other.radius-1.2f,road.length*.5f-.35f});
    const auto fits=[&](float start,float end,float left,float right) {
        return end<=limit && markingAreaFits(city,street,first?start:road.length-start,first?end:road.length-end,
                                             first?-left:left,first?-right:right);
    };
    const bool zebra=mark.signalled && city.landUse(node.position)!=LandUse::Orchard;
    const float half=road.halfWidth-.52f,travel=float(road.lanesPerDirection())*road.laneWidth();
    const float stopLeft=road.rampDirection?-.5f*travel+.10f:.31f;
    const float stopRight=road.rampDirection?.5f*travel-.10f:travel-.09f;
    const bool incoming=!road.rampDirection || (first?road.rampDirection<0:road.rampDirection>0);
    const float depth=road.lanesPerDirection()>1?2.56f:2.02f;
    for (float d=mark.start;zebra && d+depth+1.52f<=limit;d+=.70f) {
        const float stop=d+depth+1.24f;
        if (fits(d,d+depth,-half,half) && (!incoming || fits(stop,stop+.29f,stopLeft,stopRight))) {
            mark.crossing=d;
            mark.depth=depth;
            if (incoming) mark.stop=stop;
            break;
        }
    }
    if (mark.signalled && incoming && mark.stop==0.f) {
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
    mark.alternate=std::abs(rf::dot(city.streets()[*main].direction,direction))<.64f;
    return mark;
}

} // namespace relay
