#pragma once

#include "art.hpp"
#include "city/southern_ridge.hpp"
#include "mesh_lettering.hpp"

namespace relay::scenery {

// Solid individual steel channel letters, built from the vector outlines. They
// use the ridge visibility range even after the local lights leave the budget.
inline void glassportRidge(Art& a,const CityLayout& city) {
    constexpr std::string_view word="GLASSPORT";
    constexpr V3 up{0,1,0};
    const auto face=rf::normalized(V3{.68f,0,.73f});
    const auto across=rf::cross(up,face);
    const float yaw=std::atan2(face.x,face.z);
    const V3 origin{southern::signX,0,southern::signZ};
    const auto at=[&](float x,float y,float depth) {return origin+across*x+up*y+face*depth;};
    const auto grade=[&](float x,float depth) {
        const auto p=at(x,0,depth);
        return city.elevation(p.x,p.z);
    };
    constexpr Color zinc{.58f,.64f,.68f,1},white{.97f,.99f,1.f,1},plinth{.64f,.59f,.52f,1};
    constexpr float letterHeight=31.5f,tracking=2.15f,depth=1.44f;
    const float sx=(222.f-tracking*float(word.size()-1))/(relay::art::signWidth(word)-
        float(word.size()-1)*relay::art::signTracking);
    float cursor=-111.f;
    for (const char ch:word) {
        const std::string_view glyph(&ch,1);
        const float width=relay::art::signWidth(glyph)*sx,x=cursor+.5f*width;
        cursor+=width+tracking;
        const float floor=grade(0,0)+5.7f; // Surveyed datum, posts follow the local grade.
        const auto vertex=[&](float u,float v) {return at(x+sx*u,floor+(v+.5f*7.f)*(letterHeight/7.f),0.f);};
        struct Slice { float l,r,L,R,y,Y; };
        std::vector<Slice> slices;
        relay::art::signSpans(glyph,[&](float l,float r,float L,float R,float y,float Y) {
            slices.push_back({l,r,L,R,y,Y});
        });
        auto& edges=a.bucket[AnodizedTrim];
        const auto back=face*(-depth);
        for (const auto& s:slices) {
            const auto v0=vertex(s.l,s.y),v1=vertex(s.r,s.y),v2=vertex(s.R,s.Y),v3=vertex(s.L,s.Y);
            // The broad face is enamel by day. Its neutral emission follows the
            // street lighting curve at dusk even when the projectors are culled.
            a.bucket[NeutralDiffuser].quad(v0,v1,v2,v3,white,face);
            edges.quad(v3+back,v2+back,v1+back,v0+back,zinc,face*(-1.f));
            edges.quad(v0,v3,v3+back,v0+back,zinc,across*(-1.f));
            edges.quad(v1,v1+back,v2+back,v2,zinc,across);
            // Close only exposed horizontal edges. Interior span seams would
            // otherwise produce paired coplanar faces on the tops of the letters.
            const auto cap=[&](float start,float end,float y,bool top) {
                std::vector<std::pair<float,float>> covered;
                for (const auto& other:slices) if ((top?other.y:other.Y)==y)
                    covered.emplace_back(top?other.l:other.L,top?other.r:other.R);
                std::sort(covered.begin(),covered.end());
                const auto fill=[&](float l,float r) {
                    if (r<=l) return;
                    const auto u=vertex(l,y),v=vertex(r,y);
                    edges.quad(u,v,v+back,u+back,zinc,top?up:up*(-1.f));
                };
                for (const auto& [l,r]:covered) {
                    fill(start,std::min(l,end));
                    start=std::max(start,r);
                }
                fill(start,end);
            };
            cap(s.l,s.r,s.y,false);
            cap(s.L,s.R,s.Y,true);
        }
        // Each bent has its own surveyed footing. The rear braces lean into
        // the slope and support the letters above the access catwalk.
        for (float side:{-1.f,1.f}) {
            const float u=x+side*width*.275f;
            const auto pad=[&](float z) {
                const float y=grade(u,z);
                const auto p=at(u,y-.72f,z);
                a.cube(Cement,p,{2.22f,3.8f,2.52f},plinth,yaw);
                a.obstacle(p,{2.22f,3.8f,2.52f},yaw);
                return p+up*1.14f;
            };
            const auto post=pad(-2.01f);
            const auto head=at(u,floor+letterHeight*.85f,-2.01f);
            a.beam(WeatheredMetal,post,head,.49f,.50f,zinc);
            a.obstacle((post+head)*.5f,{.50f,head.y-post.y,.50f},yaw);
            a.beam(WeatheredMetal,pad(-10.2f),head,.40f,.38f,zinc);
        }
        for (float f:{.08f,.50f,.85f}) {
            a.cube(WeatheredMetal,at(x,floor+letterHeight*f,-1.69f),{width*.82f,.41f,.53f},zinc,yaw);
        }
        a.cube(WeatheredMetal,at(x,floor-.60f,-2.66f),{width+tracking,.26f,1.8f},zinc,yaw);
        // Distributed warm-white floodlights, set downslope so no projector
        // obscures the lettering when approaching from the city.
        const float base=grade(x,17.f);
        const auto foot=at(x,base,17.f);
        const auto source=foot+up*2.35f;
        const auto aim=rf::normalized(at(x,floor+letterHeight*.48f,0.f)-source);
        a.cube(Cement,foot,{1.9f,1.92f,1.65f},plinth,yaw);
        a.obstacle(foot+up*.62f,{1.9f,3.16f,1.65f},yaw);
        a.cyl(WeatheredMetal,foot+up*1.55f,{.33f,1.42f,.33f},zinc);
        a.beam(Charcoal,source-aim*.55f,source,.97f,.63f,zinc);
        a.beam(WarmDiffuser,source,source+aim*.08f,.85f,.48f,white);
        auto spot=gfx::spotLightLumens(source+aim*.13f,aim,12200.f,62.f,.28f,.61f,
            gfx::lightColorTemperature(4000.f));
        spot.sourceSpan=across*.42f;
        spot.sourceCrossSpan=rf::cross(across,aim)*.24f;
        spot.fogScattering=.055f;
        a.art.monumentSpots.push_back({spot,false});
    }
    a.flush(SceneryLayer::Ridge);
}
} // namespace relay::scenery
