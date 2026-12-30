#pragma once

#include "art.hpp"

namespace relay::scenery::motorway_tunnel {
inline constexpr V3 up{0,1,0};
inline constexpr float ceiling=7.f,lidThickness=.44f;
inline constexpr Color enamel{.74f,.79f,.80f,1},graphite{.15f,.19f,.22f,1},
    teal{.033f,.41f,.47f,1},amber{1.f,.62f,.09f,1},white{.90f,.96f,1.f,1};

// The terrain is cut 13 cm into the 38 cm wall. Follow its uncut
// elevation there, with the coping just below any crossing pavement.
inline float coping(const CityLayout& city,V3 p,V3 outside) {
    const auto sample=p+outside*.13f;
    const auto ground=city.paving(sample.x,sample.z);
    const float top=city.elevation(sample.x,sample.z);
    return top+(ground.verge<.60f || ground.driveway?-.025f:.14f);
}

// Use only the exposed portion of the road edge, exactly like the crash
// barriers. The inner walls therefore stop where a slip lane joins the bore.
inline void lining(Art& art,const CityLayout& city,V3 a,V3 b,V3 outsideA,V3 outsideB,bool covered) {
    const auto height=[&](V3 p,V3 outward) {
        return covered?ceiling:std::max(.72f,coping(city,p,outward)-p.y);
    };
    const float h=height(a,outsideA),k=height(b,outsideB);
    if (!covered && h<=.72f && k<=.72f) return;
    const auto normal=rf::normalized(outsideA+outsideB);
    const auto c=b+up*k,d=a+up*h;
    const float run=rf::flatDistance(a,b);
    auto& wall=art.bucket[BoardConcrete];
    wall.quad(a,b,c,d,enamel,normal*-1.f,run*.28f,(h+k)*.14f);
    // Close the exposed side of each retaining wall and the slab edge.
    const auto x=outsideA*.38f,y=outsideB*.38f;
    const auto topA=d+up*(covered?lidThickness:0.f),topB=c+up*(covered?lidThickness:0.f);
    wall.quad(a+x,b+y,topB+y,topA+x,enamel,normal,run*.28f,(h+k)*.14f);
    wall.quad(topA,topB,topB+y,topA+x,graphite,up,run*.28f,.13f);
    if (std::min(h,k)<1.9f || run<.03f) return;
    const auto accent=[&](float start,float end,Color tint) {
        const auto p=a-outsideA*.022f,q=b-outsideB*.022f;
        art.bucket[AnodizedTrim].quad(p+up*start,q+up*start,q+up*end,p+up*end,tint,normal*-1.f);
    };
    accent(1.13f,1.49f,teal);
    accent(1.54f,1.61f,graphite);
    if (covered) {
        // Chamfered spring line and service duct carried around the bends.
        const auto p=d-outsideA*.62f,q=c-outsideB*.62f;
        art.bucket[PressedSteel].quad(d-up*.66f,c-up*.66f,q,p,graphite,(normal+up)*-1.f,run*.30f,.27f);
        art.beam(Galvanized,p-up*.18f,q-up*.18f,.12f,.12f,enamel);
    }
}

inline void portal(Art& art,const CityLayout& city,const HighwaySection& road,float distance,float into) {
    const auto s=road.at(distance);
    const auto axis=rf::cross(s.right,up)*into;
    const auto left=s.at(road.edge(s,-1.f)),right=s.at(road.edge(s,1.f));
    const auto cap=(left+right)*.5f+up*(ceiling+.02f);
    const float width=rf::flatDistance(left,right);
    const float yaw=std::atan2(axis.x,axis.z);
    // The two sides of a mouth can be at very different elevations.
    // Close the full cut above the lintel without flattening the road above.
    const unsigned bays=unsigned(std::ceil((width+.76f)/.65f));
    auto previous=left-s.right*.38f+up*ceiling;
    const auto rim=[&](V3 p) {
        p.y=std::max(p.y+lidThickness,coping(city,p,axis));
        return p;
    };
    auto top=rim(previous);
    auto& headwall=art.bucket[BoardConcrete];
    for (unsigned i=1;i<=bays;++i) {
        const auto next=rf::mix(left-s.right*.38f,right+s.right*.38f,float(i)/float(bays))+up*ceiling;
        const auto upper=rim(next);
        headwall.quad(previous,next,upper,top,enamel,axis*-1.f);
        if (upper.y>next.y+lidThickness || top.y>previous.y+lidThickness)
            headwall.quad(top,upper,upper+axis*.38f,top+axis*.38f,graphite,up);
        previous=next;
        top=upper;
    }
    art.cube(BoardConcrete,cap,{width+1.24f,.78f,1.18f},enamel,yaw);
    art.cube(PressedSteel,cap-axis*.62f,{width+.92f,.61f,.12f},graphite,yaw);
    if ((into>0.f)==road.entrance) {
        const auto text=road.connector()?"M45  STADIUM EXPRESS":road.interchange==70u?"M45  TO M5":"M45  TO M40";
        // Positive glyph X is the approaching driver's screen right.
        lettering(art,NeutralDiffuser,text,cap-axis*.70f,rf::cross(up,axis*-1.f),up,.43f/7.f,white);
    }
    for (const float side:{-1.f,1.f}) {
        const auto n=s.right*side;
        const auto base=s.at(road.edge(s,side))+n*.26f;
        art.cube(BoardConcrete,base+up*3.68f,{.74f,7.42f,1.18f},enamel,yaw);
        const auto apron=base-axis*.62f;
        for (int i=0;i<8;i++)
            art.cube(i%2?Charcoal:Accent,apron+up*(.81f+.25f*i),{.66f,.25f,.07f},i%2?graphite:amber,yaw);
        art.cube(TunnelLed,apron+up*4.74f,{.07f,3.54f,.05f},Color{1,1,1,1},yaw);
    }
    art.flush(SceneryLayer::Infrastructure);
}

// One luminaire above each through lane. The slip's own row continues
// over the auxiliary lane until the end of the merge.
inline void fixtures(Art& art,const CityLayout& city,const HighwaySection& road) {
    const float start=road.portalStart,end=road.portalEnd;
    if (end<=start) return;
    if (start>0.f) portal(art,city,road,start,1.f);
    if (end<road.length()) portal(art,city,road,end,-1.f);
    const unsigned bays=unsigned(std::ceil((end-start)/12.f));
    const float pitch=(end-start)/float(bays);
    const float halfLength=std::min(2.40f,pitch*.40f);
    for (unsigned bay=0;bay<bays;++bay) {
        const float at=start+pitch*(float(bay)+.5f);
        const auto a=road.at(at-halfLength),b=road.at(at+halfLength);
        for (unsigned lane=0;lane<road.lanes();++lane) {
            const float dx=(float(lane)+.5f)*Highway::rampLaneWidth-road.laneHalfWidth();
            const auto p=a.at(dx)+up*(ceiling-.16f),q=b.at(dx)+up*(ceiling-.16f);
            art.beam(PressedSteel,p,q,.27f,.27f,graphite);
            art.beam(TunnelLed,p-up*.15f,q-up*.15f,.14f,.14f,{1,1,1,1});
            auto lamp=stripLight((p+q)*.5f-up*.23f,up*-1.f,(q-p)*.5f,.14f,4250.f,15.5f,.66f,1.12f,tunnelTint());
            lamp.castShadow=false;
            lamp.fogScattering=.13f;
            lamp.contactShadowReach=0.f;
            art.art.tunnelLights.push_back(lamp);
        }
        if (bay%6u==5u) art.flush(SceneryLayer::Infrastructure);
    }
    art.flush(SceneryLayer::Infrastructure);
}
}
