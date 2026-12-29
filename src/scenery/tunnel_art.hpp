#pragma once
#include "art.hpp"
#include "city/tunnels.hpp"

namespace relay::scenery {
inline void tunnelArt(Art& a,const CityLayout& city,const CityStreet& s) {
    constexpr V3 up{0,1,0};
    constexpr Color porcelain{.66f,.71f,.72f,1},graphite{.12f,.15f,.19f,1},
        stripe{.04f,.46f,.49f,1},amber{1,.59f,.11f,1},led{.88f,.95f,1,1};
    const auto& route=tunnels::plan(s);
    const auto right=s.side,forward=rf::cross(up,right);
    const float yaw=std::atan2(forward.x,forward.z);
    const float wall=s.halfWidth+.88f,edge=s.halfWidth+8.1f;
    const auto road=[&](float t) {
        auto p=s.at(t);
        p.y=city.streetElevation(s,t,0.f);
        return p;
    };
    const auto top=[&](float t) {
        auto p=road(t);
        // Fit the slab under the pitch. The linear parks follow the native grade.
        p.y=s.tunnel==1?tunnels::stadiumDeck:p.y+route.cut;
        return p;
    };
    a.flush(SceneryLayer::Infrastructure);
    // Retaining walls taper back to kerb height on the entrance grades.
    for (float end:{0.f,s.length}) {
        const float dir=end==0.f?1.f:-1.f;
        const auto axis=forward*dir;
        for (float t=19.f;t<route.portal;t+=5.f) {
            const float dt=std::min(5.f,route.portal-t);
            const float station=end+dir*(t+.5f*dt);
            const float h=.85f+route.cut*tunnels::progress(s,station);
            for (float side:{-1.f,1.f}) {
                const auto foot=road(station)+right*(wall*side)-up*.38f;
                a.cube(BoardConcrete,foot+up*(h*.5f),{.44f,h,dt+.03f},porcelain,yaw);
                a.cube(PressedSteel,foot+up*h,{.51f,.12f,dt+.04f},graphite,yaw);
                a.obstacle(foot+up*(h*.5f),{.44f,h,dt},yaw);
            }
        }
        const float at=end+dir*route.portal;
        const auto cap=top(at);
        for (float side:{-1.f,1.f}) {
            const auto leg=cap+right*((wall+.36f)*side);
            const float h=cap.y-road(at).y;
            a.cube(BoardConcrete,leg-up*(h*.5f),{1.18f,h+.20f,1.42f},porcelain,yaw);
            for (int n=0;n<6;++n)
                a.cube(n%2?Charcoal:Accent,leg-axis*.74f-up*(h-1.42f+.18f*n),
                    {.68f,.18f,.09f},n%2?graphite:amber,yaw);
        }
        const auto sign=cap-axis*.48f+up*.18f;
        a.cube(PressedSteel,sign,{wall*2.f+2.f,1.35f,.83f},graphite,yaw);
        lettering(a,NeutralDiffuser,route.name,sign-axis*.44f,right*dir,up,.68f,led);
        a.flush(SceneryLayer::Infrastructure);
    }
    const float run=s.length-2.f*route.portal;
    const unsigned spans=unsigned(std::ceil(run/11.f));
    for (unsigned i=0;i<spans;++i) {
        const float t0=route.portal+run*float(i)/spans,t1=route.portal+run*float(i+1)/spans;
        const auto p=top(t0),q=top(t1),u=p-up*tunnels::slab,v=q-up*tunnels::slab;
        const auto start=road(t0)-up*.23f,finish=road(t1)-up*.23f;
        const auto x0=s.lateral(t0),x1=s.lateral(t1);
        const auto across=rf::normalized(x0+x1);
        const auto axis=rf::cross(up,across);
        const float heading=std::atan2(axis.x,axis.z);
        const auto w0=x0*edge,w1=x1*edge;
        a.art.rainCover.addQuad(p-w0,p+w0,q+w1,q-w1);
        a.art.promenade.addStackedQuad(p-w0,p+w0,q+w1,q-w1,false,tunnels::slab);
        a.bucket[s.tunnel==1?Cement:Lawn].quad(p-w0,p+w0,q+w1,q-w1,
            s.tunnel==1?porcelain:Color{.34f,.49f,.25f,1},up);
        a.bucket[BoardConcrete].quad(u-w0,v-w1,v+w1,u+w0,graphite,up*(-1.f));
        if (i==0 || i+1==spans) {
            const auto cap=i==0?p:q;
            a.cube(BoardConcrete,cap-up*(tunnels::slab*.5f),{2.f*edge,tunnels::slab,.29f},porcelain,yaw);
        }
        if (s.tunnel!=1) {
            const auto walk=right*1.72f;
            a.bucket[Cement].quad(p-walk+up*.035f,p+walk+up*.035f,q+walk+up*.035f,q-walk+up*.035f,porcelain,up);
            const auto bed=(p+q)*.5f+right*(i%2?4.f:-4.f);
            a.cube(BoardConcrete,bed+up*.18f,{1.9f,.40f,4.6f},porcelain,yaw);
            a.rounded(Foliage,bed+up*.67f,{1.66f,.68f,4.32f},{.18f,.38f,.16f,1},yaw);
            a.obstacle(bed+up*.44f,{1.9f,.9f,4.6f},yaw);
        }
        for (float side:{-1.f,1.f}) {
            const auto n=across*side;
            const auto r0=x0*((wall-.22f)*side),r1=x1*((wall-.22f)*side);
            const auto foot=start+r0,last=finish+r1;
            a.bucket[BoardConcrete].quad(foot,last,v+r1,u+r0,porcelain,n*(-1.f));
            const float h=.5f*(u.y+v.y-start.y-finish.y);
            a.obstacle((foot+last)*.5f+n*.22f+up*(h*.5f),{.44f,h+.52f,rf::flatDistance(foot,last)+.04f},heading);
            a.beam(PressedSteel,foot,last,.16f,.98f,graphite);
            a.beam(AnodizedTrim,foot+up*1.46f,last+up*1.46f,.07f,.23f,stripe);
            a.beam(PressedSteel,foot,u+r0,.09f,.08f,graphite);
            a.beam(PressedSteel,u+r0*.82f,v+r1*.82f,.24f,.32f,graphite);
            if (i%4u==2u) {
                const auto door=(foot+last)*.5f-n*.045f+up*1.47f;
                a.cube(PressedSteel,door,{.10f,2.52f,1.65f},stripe,heading);
                a.cube(TunnelLed,door+up*1.36f,{.15f,.19f,1.f},led,heading);
            }
            const auto lamp=(u+v)*.5f+n*(s.halfWidth*.53f)-up*.16f;
            a.cube(PressedSteel,lamp+up*.07f,{.62f,.21f,4.26f},graphite,heading);
            a.cube(TunnelLed,lamp-up*.065f,{.39f,.08f,3.98f},led,heading);
            auto light=stripLight(lamp-up*.14f,up*(-1.f)-n*.12f,axis*1.95f,.16f,
                                  4650.f,15.5f,.64f,1.12f,led);
            light.fogScattering=.18f;
            a.art.tunnelLights.push_back(light);
        }
        if (i%4==3 || i+1==spans) a.flush(SceneryLayer::Infrastructure);
    }
}
}
