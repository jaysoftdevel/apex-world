#pragma once

#include "northstar_facilities.hpp"
#include "northstar_entry.hpp"
#include "mesh_lettering.hpp"
#include "road_surface.hpp"
#include "venue_detail.hpp"

namespace relay::scenery::northstar_venue {

// Northstar is approached from the west. Both sides of the gantry have
// their own wayfinding and the offices face the spectator footpath.
inline constexpr V3 west{1,0,0},north{0,0,1};
inline constexpr Color graphite{.074f,.105f,.137f,1},safety{1.f,.67f,.06f,1},stripe{.95f,.95f,.88f,1};

inline void legend(Art& a,std::string_view text,V3 center,V3 right,float width,float height,
                   Finish ink=SignWhite,Color color=cream) {
    const float size=std::min(width/relay::art::signWidth(text),height/7.f);
    lettering(a,ink,text,center,right,up,size,color);
}

inline void solid(Art& a,Finish material,V3 center,V3 size,Color tint) {
    a.cube(material,center,size,tint);
    a.obstacle(center,size);
}

inline void fenceLine(Art& a,V3 from,V3 to) {
    const auto run=to-from;
    const auto direction=rf::normalized(run);
    const auto normal=rf::cross(direction,up);
    const int panels=int(std::ceil(rf::length(run)/3.2f));
    const auto span=run/float(panels);
    const auto base=(from+to)*.5f;
    a.beam(BoardConcrete,from+up*.17f,to+up*.17f,.23f,.34f,ice);
    a.beam(Galvanized,from+up*2.08f,to+up*2.08f,.067f,.065f,ice);
    a.obstacle(base+up*1.04f,{.17f,2.08f,rf::length(run)},std::atan2(direction.x,direction.z));
    for (int i=0;i<=panels;++i) {
        const auto foot=from+span*float(i);
        a.cube(Galvanized,foot+up*1.05f,{.094f,2.12f,.094f},ice);
        if (i<panels) {
            const auto corner=foot+up*.32f;
            a.bucket[Fence].quad(corner,corner+span,corner+span+up*1.76f,corner+up*1.76f,
                ice,normal,rf::length(span)/.24f,6.f);
        }
    }
}

inline void bollard(Art& a,float x,float z) {
    const auto foot=p(x,0,z);
    a.cyl(Charcoal,foot+up*.14f,{.38f,.28f,.38f});
    a.cyl(White,foot+up*.64f,{.235f,1.14f,.235f},safety);
    for (float h:{.84f,1.08f}) a.cyl(Rubber,foot+up*h,{.248f,.125f,.248f});
    a.obstacle(foot+up*.62f,{.26f,1.24f,.26f});
}

inline void checkpointHouse(Art& a,float side) {
    const float z=70.f+side*10.35f;
    const auto ground=p(401,0,z);
    solid(a,BoardConcrete,ground+up*.18f,{8.6f,.36f,4.27f},ice);
    solid(a,PaintedCladding,ground+up*.77f,{6.94f,1.04f,3.8f},cream);
    a.obstacle(ground+up*2.34f,{6.95f,2.4f,3.81f});
    a.cube(ArchitecturalGlass,ground+up*2.24f,{6.91f,1.94f,3.76f},{.43f,.64f,.71f,1});
    for (float end:{-1.f,1.f}) {
        for (int i=-2;i<=2;++i)
            a.cube(AnodizedTrim,ground+V3{i*1.73f,2.22f,end*1.89f},{.087f,2.06f,.096f},graphite);
        a.cube(AnodizedTrim,ground+V3{end*3.48f,2.22f,0},{.09f,2.f,.08f},graphite);
        // Position the legend above eye level, clear of the crash posts.
        a.cube(White,ground+V3{end*3.79f,3.19f,0},{.095f,.62f,4.35f},navy);
        legend(a,side<0?"SECURITY":"PASSES",ground+V3{end*3.86f,3.19f,0},north*-end,3.71f,.38f,NeutralDiffuser);
        for (float dz:{-1.6f,1.6f}) bollard(a,401+end*4.85f,z+dz);
        // Housed CCTV on the inner canopy post, aimed at the approach.
        const auto mount=ground+V3{end*3.88f,3.91f,-side*1.89f};
        const auto camera=mount+V3{end*.41f,.12f,-side*.41f};
        a.beam(AnodizedTrim,mount,camera,.089f,.087f,ice);
        a.cube(White,camera,{.55f,.24f,.27f},cream);
        a.cube(White,camera+V3{end*.05f,.135f,0},{.7f,.042f,.32f},ice);
        a.cube(Charcoal,camera+V3{end*.282f,0,0},{.055f,.19f,.22f});
    }
    a.cube(BridgeSteel,ground+up*3.29f,{7.55f,.24f,4.36f},navy);
    a.cube(WarmDiffuser,ground+up*3.15f,{7.4f,.056f,4.24f},cream);
    a.cube(AnodizedTrim,ground+V3{0,1.29f,-side*1.96f},{7.06f,.096f,.49f},ice);
    a.cube(StandingSeamRoof,ground+V3{-.94f,1.65f,side*1.92f},{1.19f,2.66f,.11f},navy);
    a.cube(SatinGlass,ground+V3{-.94f,2.08f,side*1.99f},{.91f,1.14f,.05f});
    // The monitors stand on the lane-side counter in front of the glazing.
    for (float dx:{-.85f,1.23f}) {
        a.cube(Charcoal,ground+V3{dx,1.61f,-side*2.f},{.78f,.48f,.10f});
        a.cube(InteriorCool,ground+V3{dx,1.62f,-side*2.06f},{.70f,.38f,.022f},aqua);
    }
}

inline void checkpointFittings(Art& a,float side) {
    const auto foot=p(401,0,70.f+side*10.35f);
    const auto front=north*-side;
    for (float dx:{-.85f,1.23f}) {
        const venue::Face monitor{a,foot+V3{dx,1.62f,-side*2.071f},front};
        monitor.box(AnodizedTrim,0,-.268f,-.076f,{.14f,.10f,.086f},graphite);
        monitor.plate(White,-.206f,0,.005f,.18f,.28f,graphite);
        for (int i=0;i<3;++i)
            monitor.plate(White,.099f,.10f-.1f*i,.005f,.339f-.065f*i,.045f,graphite);
    }
    for (float end:{-1.f,1.f}) {
        const venue::Face window{a,foot+V3{3.47f*end,0,0},west*end};
        window.box(AnodizedTrim,0,1.26f,0,{3.85f,.12f,.205f},graphite);
        window.box(White,0,.54f,.013f,{3.79f,.14f,.053f},aqua);
        window.box(AnodizedTrim,0,2.52f,.025f,{3.81f,.058f,.084f},graphite);
        window.box(AnodizedTrim,0,1.96f,.03f,{3.81f,.037f,.086f},ice);
        venue::louvres({a,window.at(end*side*.92f,.943f,0),west*end},1.26f,.42f);
        venue::reader({a,window.at(-end*side*.84f,.943f,0),west*end});
    }
    venue::transaction({a,foot+V3{-2.45f,1.338f,-side*1.88f},front});
    venue::transaction({a,foot+V3{2.45f,1.338f,-side*1.88f},front});
    const venue::Face staff{a,foot+V3{-.94f,0,side*1.975f},north*side};
    staff.plate(White,0,.572f,.006f,1.05f,.32f,ice);
    staff.box(AnodizedTrim,.321f,1.21f,.048f,{.34f,.067f,.106f},ice);
    venue::reader({a,staff.at(.837f,1.42f,-.074f),north*side});
    a.cube(AnodizedTrim,foot+V3{0,2.61f,-side*1.92f},{6.97f,.073f,.082f},graphite);
    // Bolt plates, reflective bands and tension rods at both canopy feet.
    const float z=70.f+side*8.46f;
    for (float x:{397.12f,404.88f}) {
        for (float y:{.48f,1.57f,1.82f})
            a.cube(White,p(x,y,z),{.404f,.117f,.404f},graphite);
        a.cube(AnodizedTrim,p(x,5.43f,z),{.74f,.22f,.75f},ice);
        a.beam(AnodizedTrim,p(x,4.32f,z),p(x,5.48f,z-side*3.18f),.08f,.082f,ice);
        a.cube(White,p(x,5.47f,z-side*3.18f),{.55f,.21f,1.01f},navy);
    }
}

inline void checkpoint(Art& a) {
    // The highest point of a raised boom is outside the canopy footprint.
    constexpr float clear=5.6f;
    a.art.rainCover.addRoof(p(401,clear,70),{4.6f,0,0},{0,0,13.f});
    a.cube(StandingSeamRoof,p(401,clear+.22f,70),{9.2f,.44f,26.f},graphite);
    a.cube(White,p(401,clear-.025f,70),{9.12f,.075f,25.89f},cream);
    for (float side:{-1.f,1.f}) {
        checkpointHouse(a,side);
        const float z=70.f+side*8.46f;
        for (float x:{397.12f,404.88f}) {
            solid(a,BridgeSteel,p(x,2.84f,z),{.36f,5.68f,.36f},navy);
            a.cube(White,p(x,1.11f,z),{.39f,1.77f,.39f},safety);
            a.beam(AnodizedTrim,p(x,3.7f,z),p(x,5.44f,z-side*2.1f),.17f,.17f,ice);
        }
        const float lane=70.f+side*3.5f;
        a.cube(NeutralDiffuser,p(401,5.51f,lane),{5.7f,.06f,.32f},ice);
        wash(a,p(401,5.42f,lane),{0,-1,0},2550.f,12.f,2.66f,cream);
        const float x=401.f+side*4.57f;
        a.cube(White,p(x,6.37f,70),{.22f,1.92f,26.24f},navy);
        a.cube(White,p(x+side*.12f,5.50f,70),{.055f,.16f,26.25f},aqua);
        legend(a,side>0?"NORTHSTAR MOTOR PARK":"GLASSPORT  /  CITY EXIT",p(x+side*.14f,6.42f,70),
               north*-side,17.4f,1.02f,NeutralDiffuser);
        for (float end:{-1.f,1.f}) for (int i=0;i<8;++i) for (int j=0;j<4;++j)
            a.cube(White,p(x+side*.125f,5.87f+.37f*j,70+end*(9.6f+.38f*i)),
                {.046f,.351f,.366f},(i+j)%2?cream:orange);
        for (float laneSide:{-1.f,1.f}) {
            const float center=70.f+3.5f*laneSide;
            const bool admitted=side!=laneSide;
            // Both directions use the same suspended housing.
            if (side>0) {
                a.cube(Charcoal,p(401,4.91f,center),{.22f,1.f,5.56f});
                for (float dz:{-2.f,2.f}) a.cube(Galvanized,p(401,5.48f,center+dz),{.08f,.32f,.08f},ice);
            }
            a.cube(White,p(401+side*.124f,4.91f,center),{.041f,.89f,5.34f},admitted?navy:Color{.55f,.035f,.023f,1});
            legend(a,admitted?(side>0?"01   ENTRY":"02   EXIT"):"NO ENTRY",
                p(401+side*.166f,4.92f,center),north*-side,4.93f,.52f,NeutralDiffuser);
        }
    }
    for (const auto& gate:northstar::entryArms) {
        a.rounded(White,gate.hinge-up*.39f,{.63f,1.32f,.47f},orange);
        a.cube(Charcoal,gate.hinge+up*.21f,{.65f,.26f,.49f});
        a.obstacle(gate.hinge-up*.38f,{.63f,1.35f,.47f});
        // Channel vehicles into the middle of the approach. Paint follows
        // the road crown and the tapered section ends short of the P1 turn.
        const auto line=gate.center(0.f)-gate.approach*2.65f;
        const auto point=[&](float along,float across) {
            auto pos=line+gate.approach*along+gate.arm*across;
            pos.y=a.pavingGrid.elevation(cityLayout(),pos)+.033f;
            return roadPaintVertex(pos,up,stripe,.15f);
        };
        auto& paint=a.bucket[RoadPaint];
        for (int i=-3;i<3;++i) {
            const float edge=.8f*i;
            paint.smoothQuad(point(0,edge),point(.38f,edge),point(.38f,edge+.8f),point(0,edge+.8f));
        }
        for (float side:{-1.f,1.f}) for (int i=-9;i<6;++i) {
            const auto border=[&](float at,float offset) {
                return point(at,side*(2.5f+.18f*std::max(0.f,-at-6.f))+offset);
            };
            const float t=float(i);
            paint.smoothQuad(border(t,-.074f),border(t+1,-.074f),border(t+1,.074f),border(t,.074f));
        }
    }
    a.flush();

    for (float side:{-1.f,1.f}) checkpointFittings(a,side);
    // Keep service hatches and warning stripes on the two vertical faces
    // normal to the boom's axis of rotation. The arm sweeps in the YZ plane.
    for (const auto& gate:northstar::entryArms) for (float end:{-1.f,1.f}) {
        const venue::Face pedestal{a,gate.hinge+west*(end*.315f),west*end};
        pedestal.plate(White,0,-.51f,.009f,.35f,.83f,graphite);
        pedestal.plate(White,0,-.54f,.015f,.304f,.71f,ice);
        for (int i=-1;i<=1;++i) pedestal.plate(White,0,-.68f+i*.067f,.021f,.23f,.025f,graphite);
        pedestal.box(AnodizedTrim,0,.01f,.023f,{.23f,.23f,.06f},graphite);
        pedestal.box(White,0,.01f,.062f,{.141f,.141f,.035f},ice);
        pedestal.plate(White,0,.215f,.02f,.36f,.084f,safety);
    }
    a.flush(SceneryLayer::ArchitectureDetail);
}

inline void office(Art& a,float x,int sections,int floors,std::string_view name) {
    const float width=3.45f*sections,top=3.82f*floors+.24f;
    solid(a,PaintedCladding,p(x,top*.5f,94.f),{width,top,12.f},ice);
    a.art.rainCover.addRoof(p(x,top,94),{width*.5f,0,0},{0,0,6});
    a.cube(StandingSeamRoof,p(x,top+.19f,94.f),{width+.65f,.4f,12.76f},navy);
    for (int level=0;level<floors;++level) {
        const float y=level*3.82f+2.01f;
        for (int i=0;i<sections;++i) {
            const float dx=x+3.45f*(i-.5f*float(sections-1));
            const bool door=level==0 && i==sections/2;
            a.cube(CurtainGlass,p(dx,door?1.66f:y,87.89f),{3.28f,door?3.f:2.59f,.16f},ice);
            a.cube(AnodizedTrim,p(dx,y-.21f,87.79f),{.072f,3.38f,.072f},graphite);
            if (door) {
                for (float side:{-1.f,1.f})
                    a.cube(Galvanized,p(dx+.18f*side,1.56f,87.69f),{.045f,.84f,.11f},ice);
            } else {
                a.cube(White,p(dx,y-1.42f,87.80f),{3.34f,.15f,.46f},navy);
            }
        }
        // West-facing return facade, visible from the public ring.
        for (float side:{-1.f,1.f}) for (int j=0;j<4;++j) {
            const float edge=x+side*(width*.5f+.06f);
            a.cube(SatinGlass,p(edge,y,89.5f+j*3.f),{.11f,2.52f,2.77f},{.43f,.57f,.67f,1});
            a.cube(BridgeSteel,p(edge+.22f*side,y+1.41f,89.5f+j*3.f),{.78f,.15f,3.f},navy);
        }
    }
    a.cube(AnodizedTrim,p(x,3.70f,86.67f),{width+.38f,.27f,3.01f},graphite);
    a.cube(White,p(x,3.8f,85.16f),{width+.45f,.99f,.18f},navy);
    a.cube(White,p(x,3.33f,85.05f),{width+.45f,.075f,.13f},aqua);
    legend(a,name,p(x,3.81f,85.04f),west*-1.f,width-2.f,.54f,NeutralDiffuser);
    a.art.rainCover.addRoof(p(x,3.8f,86.57f),{width*.5f,0,0},{0,0,1.5f});
    for (float side:{-1.f,1.f}) {
        const float dx=x+side*(width*.5f-1.f);
        solid(a,BridgeSteel,p(dx,1.85f,85.71f),{.22f,3.7f,.22f},graphite);
        a.cube(WarmDiffuser,p(x+side*3.25f,3.53f,86.52f),{3.64f,.08f,.22f},cream);
        wash(a,p(x+side*3.25f,3.42f,86.52f),{0,-1,-.28f},1250.f,8.f,1.55f,cream);
        a.cube(CorrugatedMetal,p(x+side*2.7f,top+.89f,95.3f),{2.57f,1.1f,2.64f},ice);
        a.cyl(Charcoal,p(x+side*2.7f,top+1.46f,95.3f),{1.7f,.12f,1.7f});
    }
    a.flush();

    // Public doors have accessible push plates and a transverse band on
    // each glass leaf. The rear elevation carries services and staff access.
    const venue::Face entrance{a,p(x,0,87.81f),north*-1.f};
    entrance.box(AnodizedTrim,0,2.76f,.04f,{3.33f,.081f,.096f},graphite);
    entrance.box(AnodizedTrim,0,.164f,.064f,{3.36f,.055f,.19f},ice);
    for (float side:{-1.f,1.f}) {
        entrance.plate(White,side*.84f,.342f,.008f,1.51f,.289f,ice);
        entrance.plate(White,side*.84f,1.53f,.008f,1.51f,.104f,aqua);
        entrance.box(AnodizedTrim,side*1.58f,1.63f,.048f,{.092f,2.94f,.13f},graphite);
        const float edge=x+side*(width*.5f-1.f);
        a.beam(AnodizedTrim,p(edge,2.42f,85.71f),p(edge,3.54f,86.84f),.12f,.12f,ice);
        a.cube(White,p(edge,.76f,85.71f),{.24f,.206f,.24f},aqua);
        const float drain=x+side*(width*.5f-.25f);
        a.cube(AnodizedTrim,p(drain,top*.5f,100.105f),{.18f,top,.218f},graphite);
        for (float y:{.45f,top-.58f})
            a.cube(AnodizedTrim,p(drain,y,100.119f),{.29f,.126f,.247f},ice);
        const float hvac=x+side*2.7f;
        venue::louvres({a,p(hvac,top+.91f,93.98f),north*-1.f},2.22f,.78f);
        a.cube(AnodizedTrim,p(hvac,top+1.565f,95.3f),{.32f,.107f,.32f},ice);
        for (float angle:{0.f,1.0472f,2.0944f})
            a.cube(AnodizedTrim,p(hvac,top+1.538f,95.3f),{1.76f,.043f,.064f},ice,angle);
        venue::serviceDoor({a,p(x+side*(width*.5f-2.f),.15f,100.f),north},aqua);
        venue::louvres({a,p(x+side*2.89f,1.96f,100.f),north},3.41f,1.57f);
    }
    venue::reader({a,entrance.at(1.405f,1.21f,0),north*-1.f});
    venue::camera({a,p(x+1.22f,2.92f,87.81f),north*-1.f});
    for (int level=0;level<floors;++level) {
        const float y=level*3.82f+2.01f;
        for (int i=0;i<sections;++i) {
            if (level==0 && i==sections/2) continue;
            const float dx=x+3.45f*(i-.5f*float(sections-1));
            a.cube(AnodizedTrim,p(dx,y+.65f,87.738f),{3.29f,.068f,.175f},graphite);
            a.cube(White,p(dx,y-.36f,87.794f),{3.25f,.082f,.025f},ice);
        }
        if (level>0) {
            a.cube(White,p(x,y-.94f,100.09f),{width,.29f,.23f},navy);
            for (int i=1;i<sections-1;++i) {
                const float dx=x+3.45f*(i-.5f*float(sections-1));
                a.cube(AnodizedTrim,p(dx,y+.16f,100.03f),{3.07f,1.74f,.09f},graphite);
                a.cube(SatinGlass,p(dx,y+.16f,100.089f),{2.94f,1.59f,.034f},ice);
            }
        }
    }
    a.flush(SceneryLayer::ArchitectureDetail);
}

inline void visitorLot(Art& a) {
    // The local pavement and dropped kerb are cut directly into the city's
    // terrain by parkingEdge. Only the markings go over that surface.
    const auto marking=[&](float x,float z,float w,float d,Color color) {
        const auto corner=[&](float u,float v) {
            return roadPaintVertex(p(x+u*w,.033f,z+v*d),up,color,.19f);
        };
        a.bucket[RoadPaint].smoothQuad(corner(-.5f,-.5f),corner(-.5f,.5f),corner(.5f,.5f),corner(.5f,-.5f));
    };
    constexpr std::array rows{385.f,398.f,405.f,418.f};
    for (unsigned row=0;row<rows.size();++row) {
        const float x=rows[row],outward=row%2?-1.f:1.f;
        marking(x-outward*2.89f,0,.115f,62.f,stripe);
        for (unsigned bay=0;bay<=20;++bay) {
            const float line=3.1f*float(bay)-31.f;
            marking(x,line,5.72f,.106f,bay>=18u?aqua:stripe);
            if (bay==20u) break;
            const float z=line+1.55f;
            const auto center=p(x,.014f,z);
            // Keep the four closest spaces for visitors arriving in free roam.
            if (bay>=18u && row>=2u) {
                lettering(a,SignWhite,"P1",center+up*.026f,north*outward,west*outward,.123f,aqua);
            } else a.art.parkingBays.push_back({center,west*outward,2.91f,5.63f,0x4e530000u+row*20u+bay});
            a.cube(Rubber,p(x-outward*2.44f,.083f,z),{.22f,.121f,1.86f});
            for (float dz:{-.62f,.62f})
                a.cube(White,p(x-outward*2.44f,.15f,z+dz),{.22f,.024f,.32f},safety);
        }
    }
    for (float z=-40.f;z<59.f;z+=5.f) marking(427.f,z,.14f,2.8f,safety);
    for (float side:{-1.f,1.f}) {
        const auto head=p(427.f+2.45f*side,.045f,side*27.f);
        a.cube(White,head+V3{0,0,side*1.6f},{.19f,.012f,3.32f},stripe);
        for (float dx:{-.74f,.74f})
            a.beam(White,head,head+V3{dx,0,1.33f*side},.18f,.014f,stripe);
    }
    // Keep a pedestrian route outside the circulation lane. The flush
    // shoulder reaches the crossing, the booths and the public sidewalk.
    for (int line=0;line<9;++line) marking(422.6f+line*1.1f,53.f,.54f,2.96f,stripe);
    marking(432.35f,0,.14f,89.f,stripe);
    for (int i=0;i<30;++i) {
        const float z=-43.5f+3.f*i;
        a.cube(HonedConcrete,p(435.81f,-.013f,z),{4.93f,.093f,2.985f},ice);
        a.cube(White,p(433.18f,.028f,z),{.21f,.048f,2.986f},safety);
    }
    a.cube(HonedConcrete,p(436.49f,.011f,50.f),{4.41f,.133f,10.f},ice);
    a.cube(HonedConcrete,p(437.13f,.051f,58.45f),{3.1f,.19f,6.9f},ice);
    a.cube(HonedConcrete,p(433.16f,.011f,53.f),{2.25f,.131f,3.06f},ice);
    a.cube(HonedConcrete,p(410.44f,.020f,53.f),{22.8f,.14f,3.06f},ice);
    a.cube(HonedConcrete,p(401,.017f,56.f),{3.92f,.146f,2.94f},ice);
    for (float z:{-46.5f,46.5f}) {
        fenceLine(a,p(380,0,z),p(z>0?420.f:440.f,0,z));
        if (z>0) fenceLine(a,p(434,0,z),p(440,0,z));
    }
    for (float x:{380.f,440.f}) fenceLine(a,p(x,0,-46.5f),p(x,0,46.5f));
    // Double heads are in the divider between back-to-back rows.
    for (float z:{-27.f,0.f,27.f}) {
        const auto base=p(401.5f,0,z);
        a.cyl(Cement,base+up*.33f,{.75f,.66f,.75f});
        a.cyl(Galvanized,base+up*4.22f,{.19f,8.35f,.19f},ice);
        a.obstacle(base+up*4.2f,{.55f,8.4f,.55f});
        for (float side:{-1.f,1.f}) {
            const auto head=base+V3{side*2.4f,8.6f,0};
            a.beam(AnodizedTrim,base+up*8.15f,head,.135f,.14f,ice);
            a.rounded(AnodizedTrim,head,{1.44f,.22f,.55f},graphite);
            a.cube(NeutralDiffuser,head-up*.117f,{1.27f,.042f,.49f},ice);
            wash(a,head-up*.17f,{side*.58f,-1,0},7200.f,28.f,.64f,ice);
        }
    }
    // A tall parking blade is visible before a driver reaches the fork.
    solid(a,White,p(419.55f,2.52f,59.1f),{.51f,5.11f,3.66f},navy);
    a.cube(White,p(419.83f,3.58f,59.1f),{.15f,2.54f,3.41f},{.04f,.32f,.64f,1});
    legend(a,"P1",p(419.93f,3.62f,59.1f),north*-1.f,2.93f,1.61f,NeutralDiffuser);
    legend(a,"VISITORS",p(419.84f,1.79f,59.1f),north*-1.f,3.12f,.54f,NeutralDiffuser);
    a.cube(White,p(419.86f,1.f,59.1f),{.09f,.12f,2.04f},aqua);
    for (float dy:{-.35f,.35f}) a.beam(White,p(419.86f,1.f,58.08f),p(419.86f,1.f+dy,58.52f),.11f,.11f,aqua);
    for (float z:{-46.f,46.f}) for (float x:{392.f,411.f})
        a.cube(White,p(x,.16f,z),{15.f,.31f,.29f},ice);
    a.flush();
}

inline void admission(Art& a) {
    checkpoint(a);
    visitorLot(a);
    a.cube(HonedConcrete,p(413,.046f,91.6f),{54.f,.20f,26.8f},ice);
    office(a,403,7,2,"MOTORSPORT OPERATIONS");
    office(a,428.5f,5,1,"REGISTRATION  /  TICKETS");
    for (float x:{411.f,414.f,417.f,420.f,423.f,426.f,429.f,432.f,435.f})
        bollard(a,x,79.7f);
    fenceLine(a,p(380,0,46.5f),p(380,0,60.3f));
    fenceLine(a,p(380,0,60.3f),p(396.6f,0,60.3f));
    fenceLine(a,p(390,0,100.8f),p(438,0,100.8f));
    for (float x:{412.f,416.f}) {
        a.cyl(Galvanized,p(x,4.87f,83.5f),{.106f,9.75f,.106f});
        a.obstacle(p(x,4.87f,83.5f),{.13f,9.75f,.13f});
        a.cube(White,p(x,8.02f,83.48f),{.064f,3.28f,1.04f},x>413.f?aqua:orange);
    }
    a.flush();
}

} // namespace relay::scenery::northstar_venue
