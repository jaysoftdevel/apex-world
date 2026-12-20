#pragma once

#include "art.hpp"
#include "signs.hpp"

namespace relay::scenery {

// A chevron is mounted on the outside of sufficiently tight bends. Use
// local curvature, not the interchange index, to aim the symbol. No new
// obstacle is needed over the continuous cast wall.
inline void rampChevrons(Art& art,const Highway& highway,unsigned index) {
    constexpr V3 up{0,1,0};
    const auto& road=highway.sections()[index];
    const float travel=road.connector() || road.entrance?1.f:-1.f;
    for (float s=23.f;s<road.length()-22.f;s+=22.f) {
        const auto station=road.at(s);
        const auto chord=road.at(s+13.f).center-road.at(s-13.f).center;
        const auto sag=road.at(s+13.f).center+road.at(s-13.f).center-station.center*2.f;
        const float turn=rf::dot(sag,station.right);
        if (std::abs(turn)<1.07f) continue;
        const float side=turn<0.f?1.f:-1.f;
        if (!highway.hasBarrier(index,s-3.f,side) || !highway.hasBarrier(index,s,side) ||
            !highway.hasBarrier(index,s+3.f,side)) continue;
        const auto foot=station.at(road.edge(station,side)+side*Highway::barrierCenterOffset);
        if (!clearAboveRoad(highway,foot,2.4f,index)) continue;
        const bool busy=std::ranges::any_of(art.art.obstacles,[&](const auto& fixture) {
            const auto delta=fixture.position-foot;
            return std::abs(delta.x)<2.5f && std::abs(delta.z)<2.5f &&
                std::abs(delta.y)<fixture.halfExtent.y+2.6f;
        });
        if (busy) continue;
        const auto normal=rf::normalized(V3{chord.x,0,chord.z}*(-travel)-station.right*(side*3.2f));
        const auto towardCurve=rf::cross(up,normal)*(side*travel);
        const auto center=foot+up*1.83f+normal*.072f;
        const auto yaw=std::atan2(normal.x,normal.z);
        art.cube(Galvanized,foot+up*1.31f,{.075f,1.08f,.082f},{.70f,.74f,.79f,1},yaw);
        art.cube(Galvanized,center,{.697f,.86f,.067f},{.36f,.42f,.48f,1},yaw);
        const auto at=[&](float x,float y,float z) { return center+towardCurve*x+up*y+normal*z; };
        art.bucket[SignYellow].quad(at(-.32f,-.41f,.038f),at(.32f,-.41f,.038f),
            at(.32f,.41f,.038f),at(-.32f,.41f,.038f),{1,.94f,.87f,1},normal);
        for (float end:{-.365f,.365f})
            art.bucket[SignBlack].quad(at(-.27f,end,.044f),at(-.056f,end,.044f),
                at(.27f,0,.044f),at(.047f,0,.044f),{.74f,.78f,.81f,1},normal);
    }
    art.flush(SceneryLayer::Infrastructure);
}

// Concrete form ties leave shallow plugs with a darker edge. Interpolate
// against the individual face to follow grade and top taper at ramp ends.
inline void formTie(MeshBuilder& mesh,const HighwayWallFace& face,float t,float age) {
    const auto& [a,b,c,d]=face.corners;
    const auto bottom=rf::mix(a,b,t),top=rf::mix(d,c,t);
    const auto normal=face.normal;
    const auto axis=rf::normalized(b-a);
    const auto center=rf::mix(bottom,top,.64f)+normal*.009f;
    const auto u=axis*.039f,v=rf::normalized(top-bottom)*.039f;
    const auto shade=colored({.55f,.52f,.47f,1},.74f+.54f*age);
    const std::array offsets{u,u*.50f+v*.866f,v*.866f-u*.50f,u*-1.f,u*-.50f-v*.866f,u*.50f-v*.866f};
    for (unsigned i=0;i<6u;++i)
        mesh.triangle(center-normal*.005f,center+offsets[i],center+offsets[(i+1u)%6u],
            colored(shade,i<3u?.54f:1.04f),normal);
}

// The joint's across axis points onto the deck. Carry the parapet rail
// on the outside of the wall, clear of the reflectors and ramp lights.
// A shared section at each station avoids cracks in the rail on bends.
inline void parapetRail(Art& art,const HighwayWall& wall,std::size_t n,bool first,bool last) {
    constexpr V3 up{0,1,0};
    const auto& a=wall.joints[n-1u];
    const auto& b=wall.joints[n];
    const auto tangent=rf::normalized(b.center-a.center);
    const float yaw=std::atan2(tangent.x,tangent.z);
    const auto origin=[](const HighwayWall::Joint& joint) {
        return joint.center-joint.across*.184f+V3{0,1.235f,0};
    };
    // Box rail, worn on top and darker underneath. Give each run a
    // consistent finish even when its spans belong to different cells.
    const auto left=origin(a),right=origin(b);
    constexpr Color steel{.73f,.80f,.82f,1},receiver{.38f,.46f,.49f,1};
    const auto side=(a.across+b.across)*.5f;
    auto& mesh=art.bucket[Galvanized];
    const auto rim=[&](V3 p,V3 axis,float x,float y) { return p+axis*(x*.068f)+up*(y*.061f); };
    const auto strip=[&](float x,float y,float u,float v,V3 normal,Color tint) {
        mesh.quad(rim(left,a.across,x,y),rim(right,b.across,x,y),
            rim(right,b.across,u,v),rim(left,a.across,u,v),tint,normal);
    };
    for (float sign:{-1.f,1.f}) {
        strip(sign,-1,sign,1,side*sign,steel);
        strip(-1,sign,1,sign,up*sign,sign>0?colored(steel,1.15f):receiver);
    }
    const auto bracket=[&](V3 p,V3 inward,bool end) {
        const auto axis=rf::normalized(inward);
        // The channel is tied into a shoe below the crown, not suspended
        // from the reflector cap. Keep the inward lip inside the wall.
        art.cube(Galvanized,p-up*.39f,{.099f,.68f,.125f},receiver,yaw);
        art.cube(Galvanized,p-up*.59f+axis*.071f,{.133f,.282f,.215f},steel,yaw);
        if (end) art.cube(Galvanized,p,{.154f,.145f,.154f},receiver,yaw);
    };
    bracket(left,a.across,first);
    if (last) bracket(right,b.across,true);
    if (rf::flatDistance(left,right)>5.4f) bracket((left+right)*.5f,side,false);
}

// The exposed deck edge carries a folded, drained metal fascia. Its
// downstand stays entirely above the existing concrete soffit.
inline void deckFlashing(MeshBuilder& mesh,V3 a,V3 b,V3 na,V3 nb,float age) {
    constexpr V3 up{0,1,0};
    const auto outside=na+nb;
    const auto at=[](V3 p,V3 n,float x,float y){ return p+n*x-V3{0,y,0}; };
    const auto fold=[&](float x,float y,float u,float v,Color finish,V3 normal) {
        mesh.quad(at(a,na,x,y),at(b,nb,x,y),at(b,nb,u,v),at(a,na,u,v),finish,normal);
    };
    const auto finish=colored({.64f,.74f,.79f,1.f},.83f+.21f*age);
    fold(-.012f,.51f,.081f,.54f,finish,up);
    fold(.081f,.54f,.081f,.745f,finish,outside);
    fold(.081f,.745f,-.012f,.773f,colored(finish,.52f),up*-1.f);
}

// Milled rumble strip on uninterrupted outside shoulders only. Keep the
// contrast low and use the surface layer so grooves vanish before aliasing.
inline void shoulderGrooves(MeshBuilder& mesh,const HighwaySection& section,float from,float side,unsigned seed) {
    const float offset=side*(Highway::outerLaneEdge+.48f);
    constexpr float pitch=.43f;
    for (unsigned index=0;index<30;++index) {
        const auto station=section.at(from+pitch*float(index));
        if (station.auxiliary(side)>.001f) continue;
        const auto tangent=rf::normalized(rf::cross(station.right,station.normal));
        const auto p=station.at(offset)+V3{0,.016f,0};
        const auto width=station.right*(.192f+.016f*random01(seed+index));
        const auto lip=tangent*.082f;
        const auto depression=colored({.71f,.72f,.71f,1},.85f+.25f*random01(seed+index*17u));
        const auto end=p+lip*.48f;
        mesh.quad(p-width-lip,p+width-lip,end+width,end-width,depression,station.normal);
        mesh.quad(end-width,end+width,p+width+lip,p-width+lip,colored(depression,1.68f),station.normal);
    }
}

// Continuous steel nosings either side of the neoprene seal. Follow the
// actual crossfall, including on banked connectors. Stripes sit above it.
inline void deckSeal(MeshBuilder& mesh,const HighwaySection& section,float distance) {
    const auto strip=[&](float start,float end,float rise,Color tint) {
        const auto a=section.atRouteDistance(distance+start),b=section.atRouteDistance(distance+end);
        const auto edge=[&](const HighwayStation& station,float side) {
            return station.at(section.edge(station,side)-side*.16f)+V3{0,rise,0};
        };
        mesh.quad(edge(a,-1),edge(b,-1),edge(b,1),edge(a,1),tint,a.normal+b.normal);
    };
    constexpr Color steel{.83f,.88f,.91f,1},seal{.15f,.14f,.13f,1};
    strip(-.135f,-.057f,.022f,steel);
    strip(-.057f,.057f,.022f,seal);
    strip(.057f,.135f,.022f,steel);
}

} // namespace relay::scenery
