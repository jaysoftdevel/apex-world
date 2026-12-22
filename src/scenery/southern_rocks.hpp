#pragma once

#include "city/southern_ridge.hpp"
#include "city_queue.hpp"
#include "vegetation.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace relay::scenery {

namespace ridge {

// Three irregular rings form a buried foot, a broken joint face and a chipped
// upper lip. Strata run along the slope contour across all pieces in a seam.
inline void slab(Art& a,V3 foot,V3 along,V3 downhill,float radius,float height,float slope,
                 Color stone,unsigned seed) {
    auto& cliff=a.bucket[Cliff];
    constexpr unsigned sides=9;
    std::array<V3,sides> root,edge,lip;
    const float depth=radius*(.46f+.32f*random01(seed+84u));
    // Continue the downhill face below the terrain on steep cuts. A flat
    // underside at a fixed burial depth can jut out over the exposed slope.
    const float burial=depth+.4f;
    const float tilt=height*(random01(seed+15u)-.5f)*.39f;
    const V3 up{0,1,0};
    for (unsigned i=0;i<sides;++i) {
        const auto key=seed+179u*i;
        const float turn=(float(i)+random01(key)*.56f)*(2.f*rf::pi/sides);
        const float u=std::cos(turn),v=std::sin(turn);
        const V3 ray=(along*(radius*u)+downhill*(depth*v))*(.75f+.25f*random01(key+1u));
        const float top=height*(.73f+.23f*random01(key+2u)-.10f*v)+tilt*u;
        root[i]=foot+ray-up*(burial+slope*std::max(0.f,rf::dot(ray,downhill)));
        edge[i]=foot+ray*(.8f+.17f*random01(key+4u))+up*(top*(.31f+.46f*random01(key+5u)));
        lip[i]=foot+ray*(.42f+.31f*random01(key+6u))+up*top;
    }
    const V3 crown=foot+up*height;
    for (unsigned i=0;i<sides;++i) {
        const unsigned j=(i+1u)%sides;
        const auto radial=(root[i]+root[j])*.5f-foot;
        const auto out=rf::normalized({radial.x,0,radial.z});
        const Color tone=colored(stone,.84f+.23f*random01(seed+i*719u));
        // Darken the recessed foot, blending up to sun-bleached upper faces.
        // Keep a hard break between adjacent faces of the fractured stone.
        const auto normal=rf::normalized(rf::cross(root[j]-root[i],edge[i]-root[i]));
        const auto n=rf::dot(normal,out)<0.f?normal*-1.f:normal;
        cliff.smoothQuad({root[i],n,colored(tone,.39f)},{root[j],n,colored(tone,.39f)},
            {edge[j],n,tone},{edge[i],n,tone});
        cliff.quad(edge[i],edge[j],lip[j],lip[i],tone,out);
        cliff.triangle(lip[i],lip[j],crown,colored(stone,1.08f),up);
        // Keep a closed underside even where the slope drops abruptly.
        cliff.triangle(root[j],root[i],foot-up*burial,colored(stone,.48f),up*-1.f);
    }
    // Inscribe the collision volume, leaving the sloped edges forgiving.
    if (height>.85f)
        a.obstacle(foot+up*((height*.67f-depth)*.5f),{radius*1.32f,height*.67f+depth,depth*1.22f},
            std::atan2(downhill.x,downhill.z));
}

} // namespace ridge

inline void southernRocks(Art& a,const CityLayout& city) {
    constexpr V3 summit{southern::summitX,0,southern::summitZ},sign{southern::signX,0,southern::signZ};
    const auto floor=[&](V3 p) { return a.pavingGrid.elevation(city,p); };
    const auto outcrop=[&](V3 p,unsigned seed,bool crag) {
        if (!southern::inHills(p.x,p.z) || city.landUse(p)!=LandUse::Meadow) return;
        const float peak=1.f-smooth((rf::flatDistance(p,summit)-260.f)/580.f);
        const V3 east{7,0,0},north{0,0,7};
        const V3 fall{floor(p-east)-floor(p+east),0,floor(p-north)-floor(p+north)};
        const float gradient=rf::length(fall)/14.f;
        const float steep=smooth((gradient-.045f)/.22f);
        if (crag?gradient<.22f:random01(seed+3u)>.10f+.39f*steep+.46f*peak) return;
        const float size=(3.1f+2.9f*random01(seed+4u))*(1.f+.42f*steep+.54f*peak);
        const float extent=2.28f*size+1.9f;
        if (rf::flatDistance(p,sign)<136.f+extent ||
            rf::flatDistance(p,{southern::lookoutX-23.f,0,southern::lookoutZ})<22.f+extent ||
            city.sidewalkClearance(p)<extent+3.f || city.waterDistance(p.x,p.z)<extent+3.f ||
            city.highway().reserves(p,extent) || city.railway().reserves(p,extent) ||
            city.occupiesService(p,extent) || !a.clearOfStreetWalks(p,extent)) return;
        p.y=floor(p);
        if (!a.fixtureFits(p-V3{0,extent,0},extent,extent*2.f)) return;

        const float yaw=(gradient>.01f?std::atan2(fall.x,fall.z):random01(seed+11u)*2.f*rf::pi)
            +.48f*(random01(seed+8u)-.5f);
        const V3 down{std::sin(yaw),0,std::cos(yaw)},along{down.z,0,-down.x};
        const Color sandstone=seed%3u?Color{.86f,.86f,.81f,1}:Color{.83f,.89f,.91f,1};
        const float rise=.39f+.28f*steep+.13f*random01(seed+80u);
        const auto bed=[&](float x,float z) {
            auto q=p+(along*x+down*z)*size;
            q.y=floor(q);
            return q;
        };
        ridge::slab(a,p,along,down,size,size*rise,gradient,sandstone,seed);
        // Weathering splits off ledges along the joint and leaves a fan
        // of smaller, less aligned fragments at the downhill toe.
        for (unsigned i=0;i<4u+seed%4u;++i) {
            const auto key=seed+1039u*(i+1u);
            const bool shelf=i<2u;
            const auto q=shelf?bed((i?1.f:-1.f)*(.71f+.43f*random01(key)),.39f*random01(key+1u)):
                bed(2.42f*random01(key)-1.21f,.54f+.86f*random01(key+1u));
            const float r=size*(shelf?.37f+.32f*random01(key+2u):.09f+.25f*random01(key+2u));
            const float bearing=yaw+(random01(key+3u)-.5f)*(shelf?.65f:3.f);
            const V3 d{std::sin(bearing),0,std::cos(bearing)};
            ridge::slab(a,q,{d.z,0,-d.x},d,r,r*(.39f+.53f*random01(key+9u)),gradient,
                colored(sandstone,.74f+.3f*random01(key+7u)),key);
        }
        a.flush(); // The collision-bearing silhouette stays resident on all presets.
        if (gradient>.54f || random01(seed+9u)<.24f) return;
        const V3 pocket=bed(seed%2u?1.46f:-1.46f,.85f+random01(seed+51u)*.5f);
        const float spread=1.1f+1.26f*random01(seed+91u);
        const auto scrub=[&a,pocket,spread,seed] {
            const Color leaves=seed%3u?Color{.56f,.65f,.38f,1}:Color{.70f,.68f,.39f,1};
            lowShrub(a,pocket+V3{0,.14f*spread,0},spread,seed,leaves);
            a.flush(SceneryLayer::Clutter); // Fine leaf folds use VegetationDetail.
        };
        if (a.deferred) a.deferred->add(pocket,scrub);
        else scrub();
    };
    // Offset every candidate independently, biasing exposures to steep
    // faces and keeping quiet stretches of intact meadow between seams.
    const auto survey=[&](V3 origin,unsigned width,unsigned depth,float pitch,bool crag) {
        for (unsigned iz=0;iz<depth;++iz) {
            for (unsigned ix=0;ix<width;++ix) {
                const unsigned seed=(crag?718183u:22343u)+iz*150667u+ix*40507u;
                const float x=pitch*(float(ix)+.32f+.87f*random01(seed));
                const float z=pitch*(float(iz)+.32f+.87f*random01(seed+1u));
                outcrop(origin+V3{x,0,z},seed,crag);
            }
        }
    };
    // Exposed rock on the summit joins into denser ledges. The clearance
    // test for each new seam includes the solids of all preceding seams.
    survey({city.bounds().lo.x,0,city.bounds().lo.z},40,37,76.f,false);
    survey({-4520,0,-4520},33,59,32.f,true);
    // Broken bands of darker stone on the city-facing scarp. Keep the
    // service strip and projector sight lines above the upper lip clear.
    constexpr V3 normal{.68f,0,.73f},across{.73f,0,-.68f};
    for (unsigned row=0;row<13;++row) {
        for (unsigned column=0;column<38;++column) {
            const unsigned key=79843u+row*70921u+column*15107u;
            const float u=6.9f*(float(column)-18.5f)+7.3f*(random01(key)-.5f);
            const float v=37.f+float(row)*6.6f+5.f*std::sin(.041f*u+float(row)*.6f)
                +7.f*(random01(key+1)-.5f);
            V3 p=sign+across*u+normal*v;
            if (rf::flatDistance(p,{southern::lookoutX-23.f,0,southern::lookoutZ})<32.f) continue;
            const float r=4.0f+random01(key+2)*5.2f;
            const float pad=r+3.f;
            if (city.sidewalkClearance(p)<pad || city.occupiesService(p,pad)
                || !a.clearOfStreetWalks(p,pad) || city.landUse(p)!=LandUse::Meadow) continue;
            p.y=floor(p);
            const V3 dx{5,0,0},dz{0,0,5};
            const V3 fall{floor(p-dx)-floor(p+dx),0,floor(p-dz)-floor(p+dz)};
            const float slope=rf::length(fall)*.1f;
            const float seam=std::sin(.061f*u-.043f*v)+.8f*std::sin(.078f*v+.024f*u);
            if (slope<.20f || seam<-.43f || random01(key+4)<.12f) {
                if (slope<.64f && random01(key+5)<.77f)
                    lowShrub(a,p,1.3f+2.f*random01(key+6),key,{.54f,.64f,.35f,1});
                continue;
            }
            const auto down=rf::normalized(fall);
            const float h=r*(.31f+random01(key+8)*.30f);
            const auto tint=colored(Color{.67f,.73f,.80f,1},.72f+.27f*random01(key+7));
            ridge::slab(a,p,{down.z,0,-down.x},down,r,h,slope,tint,key);
            for (float side:{-1.f,1.f}) {
                auto chip=p+V3{down.z,0,-down.x}*(side*r*.73f)+down*(r*.31f);
                chip.y=floor(chip);
                const auto seed=key+(side>0.f?171u:337u);
                ridge::slab(a,chip,{down.z,0,-down.x},down,r*.42f,h*.65f,slope,tint,seed);
            }
        }
        a.flush(SceneryLayer::Ridge);
    }
}

} // namespace relay::scenery
