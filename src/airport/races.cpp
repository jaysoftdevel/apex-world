#include "city_layout.hpp"

#include <cmath>

namespace relay {
void Track::buildAirportCourse() {
    const auto& city=cityLayout();
    float station=0.f;
    V3 previous{};
    const auto add=[&](V3 local) {
        auto world=airport::toWorld(local);
        world.y=city.elevation(world.x,world.z);
        if (!points_.empty()) station+=rf::flatDistance(world,previous);
        points_.push_back({world,{},{},station,0.f});
        previous=world;
    };
    const auto straight=[&](V3 from,V3 to,bool includeEnd=true) {
        const int steps=std::max(1,int(std::ceil(rf::flatDistance(from,to)/3.f)));
        for (int step=1;step<steps+int(includeEnd);++step)
            add(rf::mix(from,to,float(step)/float(steps)));
    };
    const auto checkpoint=[&] { gates_.push_back({station,halfWidth_}); };
    const float southZ=airport::runways[0].pavement.center().z;
    const float northZ=airport::runways[1].pavement.center().z;
    if (!closed()) {
        const bool drag=venue_==Venue::RunwayThirtyDrag;
        const float direction=drag?-1.f:1.f;
        const V3 start{drag?3320.f:1475.f,0.f,drag?northZ:southZ};
        const float distance=drag?804.672f:1600.f;
        const V3 finish=start+V3{direction*distance,0.f,0.f};
        halfWidth_=drag?17.4f:15.f;
        const V3 staging=start-V3{direction*72.f,0.f,0.f};
        add(staging);
        straight(staging,start);
        const float zero=station;
        checkpoint();
        if (drag) straight(start,finish);
        else {
            V3 section=start;
            for (float fraction:{.25f,.50f,.75f,1.f}) {
                const V3 end=rf::mix(start,finish,fraction);
                straight(section,end);
                if (fraction<1.f) checkpoint();
                section=end;
            }
        }
        length_=station-zero;
        straight(finish,finish+V3{direction*(drag?550.f:410.f),0.f,0.f});
        if (drag) {
            for (auto& point:points_) point.s=direction*(airport::toLocal(point.position).x-start.x);
            length_=distance;
        } else for (auto& point:points_) point.s-=zero;
        for (auto& gate:gates_) gate.distance-=zero;
        return;
    }

    halfWidth_=7.7f;
    const V3 start{1646.f,0.f,southZ};
    constexpr float west=1313.f,east=3479.f,radius=16.f;
    const std::array corners{V3{east,0.f,southZ},V3{east,0.f,northZ},V3{west,0.f,northZ},V3{west,0.f,southZ}};
    constexpr std::array directions{V3{1,0,0},V3{0,0,1},V3{-1,0,0},V3{0,0,-1}};
    add(start);
    checkpoint();
    V3 from=start;
    for (std::size_t i=0;i<corners.size();++i) {
        const V3 incoming=directions[i],outgoing=directions[(i+1u)%directions.size()];
        const V3 entry=corners[i]-incoming*radius,exit=corners[i]+outgoing*radius;
        const V3 center=entry+outgoing*radius;
        const V3 midpoint=rf::mix(from,entry,.55f);
        straight(from,midpoint);
        checkpoint();
        straight(midpoint,entry);
        for (int step=1;step<=12;++step) {
            const float angle=rf::pi*.5f*float(step)/12.f;
            add(center+(incoming*std::sin(angle)-outgoing*std::cos(angle))*radius);
        }
        from=exit;
    }
    straight(from,start,false);
    length_=station+rf::flatDistance(previous,points_.front().position);
}
}
