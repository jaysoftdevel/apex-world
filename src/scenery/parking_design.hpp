#pragma once

#include "art.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace relay::scenery::parking_design {

inline constexpr V3 up{0,1,0};
inline constexpr Color alloy{.66f,.73f,.78f,1}, graphite{.19f,.24f,.27f,1};

// Vertical sun blades are open between rails. Vary their rotation along
// each elevation to reveal the occupied decks in oblique views.
inline void screen(Art& a,V3 foot,V3 outward,float width,float height,Color accent,float phase) {
    const auto along=rf::cross(up,outward);
    const float yaw=std::atan2(outward.x,outward.z);
    const int count=std::max(1,int(std::ceil(width/.96f)));
    const float pitch=width/float(count);
    for (int i=0;i<count;++i) {
        const float u=(float(i)+.5f)*pitch-width*.5f;
        const float wave=std::sin(u*.32f+phase);
        const auto center=foot+along*u+up*(height*.5f);
        a.cube(AnodizedTrim,center,{.115f,height,.54f},wave>.48f?accent:alloy,yaw+.84f*wave);
    }
    for (float y:{.09f,height-.09f})
        a.cube(BridgeSteel,foot+up*y-outward*.22f,{width,.18f,.15f},graphite,yaw);
}

// A 5.6 x 3.6 m stair well. The host leaves an opening in each raised slab.
// The stairs and handrails are visual, with one vehicle collider per core.
inline void stairTower(Art& a,V3 base,V3 face,unsigned floors,float spacing,Color accent) {
    const auto right=rf::cross(up,face);
    const float yaw=std::atan2(face.x,face.z);
    const auto at=[&](float x,float y,float z) { return base+right*x+up*y+face*z; };
    const float height=float(floors-1u)*spacing+2.94f;
    a.obstacle(base+up*(height*.5f),{5.6f,height,3.6f},yaw);
    a.cube(BoardConcrete,at(.57f,height*.5f,-1.7f),{4.46f,height,.20f},accent,yaw);
    for (float side:{-1.f,1.f}) {
        a.cube(PressedSteel,at(side*2.7f,height*.5f,0),{.20f,height,3.6f},graphite,yaw);
        a.cube(AnodizedTrim,at(side*2.7f,height*.5f,1.86f),{.26f,height,.14f},accent,yaw);
    }
    a.cube(StandingSeamRoof,at(0,height,0),{6.f,.22f,4.18f},graphite,yaw);
    a.cube(NeutralDiffuser,at(0,height-.14f,1.96f),{5.55f,.076f,.10f},{},yaw);
    constexpr std::array digits{"1","2","3","4","5","6"};
    const unsigned steps=spacing>3.6f?11u:10u;
    const float rise=.5f*spacing/float(steps),run=3.12f/float(steps);
    for (unsigned floor=0;floor<floors;++floor) {
        const float y=float(floor)*spacing;
        a.cube(BoardConcrete,at(-2.08f,y-.09f,0),{1.04f,.18f,3.6f},alloy,yaw);
        a.cube(GuideBoard,at(-2.08f,y+1.12f,1.84f),{1.08f,1.72f,.13f},accent,yaw);
        lettering(a,SignWhite,digits[floor],at(-2.08f,y+1.12f,1.92f),right,up,.14f);
        a.cube(NeutralDiffuser,at(.38f,y+2.47f,-1.57f),{3.88f,.075f,.076f},{},yaw);
        if (floor+1u==floors) {
            a.cube(BridgeSteel,at(.52f,y+1.f,1.68f),{4.16f,.10f,.10f},alloy,yaw);
            break;
        }
        a.cube(BoardConcrete,at(2.08f,y+.5f*spacing-.09f,0),{1.04f,.18f,3.6f},alloy,yaw);
        a.cube(Galvanized,at(2.08f,y+.5f*spacing+.94f,1.48f),{1.04f,.066f,.066f},alloy,yaw);
        for (float dir:{1.f,-1.f}) {
            const float bottom=y+(dir>0.f?0.f:.5f*spacing);
            const auto stair=[&](float t,float h,float z) {
                return at(dir*(t*3.12f-1.56f),bottom+t*.5f*spacing+h,dir*.80f+z);
            };
            for (unsigned j=0;j<steps;++j)
                a.cube(BoardConcrete,stair((float(j)+.5f)/float(steps),0.f,0.f),
                       {run,rise,1.48f},alloy,yaw);
            for (float edge:{-.68f,.68f}) {
                a.beam(BridgeSteel,stair(0,-.17f,edge),stair(1,-.17f,edge),.11f,.21f,graphite);
                a.beam(Galvanized,stair(0,.94f,edge),stair(1,.94f,edge),.066f,.066f,alloy);
                for (float t:{.05f,.5f,.95f})
                    a.beam(BridgeSteel,stair(t,-.12f,edge),stair(t,.94f,edge),.053f,.053f,graphite);
            }
        }
    }
}

} // namespace relay::scenery::parking_design
