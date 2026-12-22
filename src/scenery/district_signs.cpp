#include "signs.hpp"
#include "districts.hpp"
#include "furniture.hpp"
#include "mesh_lettering.hpp"
#include "props.hpp"

namespace relay::scenery {
namespace {
constexpr V3 up{0,1,0};
constexpr float height=1.05f,mid=2.76f;

bool publicApproach(const CityStreet& road,bool forward) {
    return road.access==CityStreet::AirportAccess::Public && !road.rampDirection &&
        road.circuit==CircuitSection::None && !road.circleRadius && road.kind!=StreetKind::Drag &&
        (!road.travelDirection() || forward==(road.travelDirection()>0));
}

void buildBoard(Art& art,const DistrictSign& board) {
    const auto& district=mapDistricts[board.to];
    const auto center=board.foot+up*mid+board.normal*.13f;
    const auto half=board.width*.5f;
    art.flush();
    constexpr float postHeight=mid+.34f;
    const float yaw=std::atan2(board.normal.x,board.normal.z);
    const auto anchor=art.art.obstacles.size();
    signPost(art,board.foot,postHeight,false);
    const auto post=art.roadsideProp(board.foot+up*(postHeight*.5f),{.105f,postHeight,.105f},
                                     yaw,RoadsideKind::DistrictPost);
    art.flushRoadside(post);
    const auto panel=roadPanel(art,center,board.normal,board.width,height,RouteBlue,SignWhite);
    // A small district-colour key ties these physical signs to the map legend.
    const auto strip=[&](float x,float y,float w,float h) {
        art.bucket[SignWhite].quad(panel.at(x-w,y-h),panel.at(x+w,y-h),
            panel.at(x+w,y+h),panel.at(x-w,y+h),district.ink,panel.normal);
    };
    strip(0,.068f,half-.16f,.014f);
    strip(-half+.256f,.241f,.095f,.095f);
    signText(art,panel,"GLASSPORT",.066f,.246f,.156f);
    // Keep an extra inset around long names, including GLASSPORT RIDGE.
    auto legend=panel;
    legend.width-=.31f;
    signText(art,legend,district.name,0,-.185f,.335f);
    const auto plate=art.roadsideProp(center,{board.width,height,.097f},yaw,RoadsideKind::DistrictPanel);
    art.art.obstacles[anchor].releasePanel=plate;
    art.flushRoadside(plate);
    art.art.districtSigns.push_back(board);
    ++art.art.streetSigns;
}

// Sample the lane on the approach, including the street on the far side of
// the junction. Roads running along a border are not crossing it.
unsigned previousDistrict(const CityLayout& city,unsigned id,bool forward,unsigned target) {
    const auto& road=city.streets()[id];
    const auto node=road.junctions[forward?0u:1u];
    const auto& origin=city.junctions()[node];
    if (!nearDistrict(origin.position,target,origin.radius+5.f)) return target;
    const auto ahead=road.heading(forward?0.f:road.length,forward);
    unsigned source=target;
    float best=-1.f;
    for (const auto other:origin.streets) {
        if (other==id) continue;
        const auto& in=city.streets()[other];
        const bool toward=in.junctions[1]==node;
        if (!publicApproach(in,toward)) continue;
        const float distance=std::min(in.length*.70f,origin.radius+28.f);
        const float station=toward?in.length-distance:distance;
        const auto p=in.at(station,in.laneCenter(toward,0));
        const auto from=relay::districtAt(p);
        if (from==target || nearDistrict(p,from,12.f)) continue;
        const float score=rf::dot(in.heading(station,toward),ahead);
        if (score>best) { best=score; source=from; }
    }
    return source;
}

void placeEntrance(Art& art,const CityLayout& city,unsigned id,bool forward,
                   unsigned from,unsigned to,float start,float end) {
    const auto& road=city.streets()[id];
    const float sign=forward?1.f:-1.f;
    const auto& junctions=city.junctions();
    const float lo=std::max(start+19.f,junctions[road.junctions[forward?0u:1u]].radius+10.f);
    const float hi=std::min({start+85.f,end-11.f,road.length-junctions[road.junctions[forward?1u:0u]].radius-10.f});
    const float width=std::clamp(.042f*relay::art::signWidth(mapDistricts[to].name)+.42f,2.38f,3.54f);
    for (float distance=lo;distance<=hi;distance+=4.f) {
        const float station=forward?distance:road.length-distance;
        const auto lane=road.at(station,road.laneCenter(forward,0));
        if (relay::districtAt(lane)!=to || nearDistrict(lane,to,18.f)) continue;
        const auto normal=road.heading(station,forward)*-1.f;
        const auto right=rf::cross(up,normal);
        for (const float gap:{.64f,1.16f,1.88f}) {
            auto foot=road.at(station,sign*(road.halfWidth+width*.5f+gap));
            if (relay::districtAt(foot)!=to || !streetFixtureFits(art,city,foot,.32f)) continue;
            foot.y=art.pavingGrid.elevation(city,foot);
            const auto across=right*(width*.5f);
            const auto center=foot+up*mid+normal*.13f;
            if (city.roadClearance(foot-across)<.42f || city.roadClearance(foot+across)<.42f ||
                !art.fixtureFits(foot,.24f,mid+.38f) || !art.spanFits(center-across,center+across,.60f)) continue;
            bool clear=true;
            for (float t:{-1.f,0.f,1.f})
                clear&=clearAboveRoad(city.highway(),foot+across*t,mid+height*.5f+.18f);
            if (!clear) continue;
            // Keep the main approaches when two nearby streets share an entrance.
            for (const auto& existing:art.art.districtSigns)
                if (existing.to==to && rf::flatDistance(foot,existing.foot)<115.f) return;
            art.reserveFixture(foot,.24f,mid+.38f);
            art.reserveSpan(center-across,center+across,.60f);
            buildBoard(art,{foot,normal,id,from,to,station,width});
            return;
        }
    }
}
} // namespace

void districtEntranceSigns(Art& art,const CityLayout& city) {
    const auto& roads=city.streets();
    // Build once, in priority order, after the mandatory traffic controls.
    for (const bool major:{true,false}) for (unsigned id=0;id<roads.size();++id) {
        const auto& road=roads[id];
        if ((road.lanesPerDirection()>1)!=major || road.length<40.f) continue;
        for (const bool forward:{true,false}) {
            if (!publicApproach(road,forward)) continue;
            const auto district=[&](float d) {
                return relay::districtAt(road.at(forward?d:road.length-d,road.laneCenter(forward,0)));
            };
            const float entry=std::min(road.length*.35f,city.junctions()[road.junctions[forward?0u:1u]].radius+4.f);
            unsigned to=district(entry),from=previousDistrict(city,id,forward,to);
            float start=0.f;
            // Some streets cross a motorway between junctions. Only place a
            // board inside a sustained run of the new district on this lane.
            for (float d=entry+6.f;d<road.length;d+=6.f) {
                const auto next=district(d);
                if (next==to) continue;
                if (from!=to) placeEntrance(art,city,id,forward,from,to,start,d-3.f);
                start=d-3.f;
                from=to;
                to=next;
            }
            if (from!=to) placeEntrance(art,city,id,forward,from,to,start,road.length);
        }
    }
}
} // namespace relay::scenery
