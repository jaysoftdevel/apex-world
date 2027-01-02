#pragma once

#include "art.hpp"
#include "northstar.hpp"
#include "track_lighting.hpp"
#include "venue_detail.hpp"
#include <array>
#include <string>

namespace relay::scenery {

namespace northstar_venue {
inline constexpr V3 up{0,1,0};
inline constexpr Color cream{.94f,.92f,.86f,1},ice{.66f,.78f,.87f,1},aqua{.055f,.78f,.76f,1},
    navy{.038f,.094f,.165f,1},orange{.98f,.265f,.055f,1},yellow{1.f,.72f,.105f,1};

inline V3 p(float x,float y,float z) { return northstar::origin+V3{x,y,z}; }

inline void wash(Art& a,V3 source,V3 aim,float lumens,float range,float width,Color tint) {
    auto lamp=stripLight(source,rf::normalized(aim),{width,0,0},.115f,lumens,range,.43f,1.10f,tint);
    addTrackSpotlight(a,lamp);
}

// Open, folded profiles keep the occupants readable at racing speed from
// either approach. The crowd uses one streamed vertex-colour material.
inline void spectator(MeshBuilder& mesh,V3 seat,unsigned seed) {
    constexpr std::array shirts{cream,navy,ice,aqua,orange,yellow,Color{.31f,.34f,.37f,1},
        Color{.084f,.13f,.64f,1},Color{.63f,.056f,.083f,1},Color{.14f,.25f,.17f,1}};
    constexpr std::array faces{Color{.88f,.54f,.36f,1},Color{.46f,.23f,.14f,1},
        Color{.20f,.086f,.056f,1},Color{.75f,.41f,.215f,1}};
    const auto shirt=colored(shirts[unsigned(random01(seed+1)*shirts.size())],.58f+.4f*random01(seed+2));
    const auto face=faces[unsigned(random01(seed+3)*faces.size())];
    const bool standing=random01(seed+4)>.89f;
    const auto hip=seat+V3{0,standing?.79f:.391f,standing?-.24f:.015f};
    const auto neck=hip+V3{.095f*(random01(seed+5)-.5f),.464f+.162f*random01(seed+6),-.079f};
    const V3 w{.154f,0,0},r{.209f,0,0},side{0,0,.131f},jaw{.095f,0,0};
    const auto head=neck+up*.214f;
    const auto cap=random01(seed+7)>.72f?shirts[(seed/17)%shirts.size()]:colored(face,.16f);
    mesh.quad(hip+w,hip-w,neck-r,neck+r,shirt);
    mesh.quad(neck+jaw,neck-jaw,head-jaw,head+jaw,face);
    mesh.quad(head-jaw-side*.32f,head-jaw+side,head+jaw+side,head+jaw-side*.32f,cap);
    for (float sign:{-1.f,1.f}) {
        const V3 outward{sign,0,0};
        const auto shoulder=neck+r*sign;
        mesh.quad(hip+w*sign,hip+w*sign+side,shoulder+side,shoulder,colored(shirt,.73f),outward);
        mesh.quad(neck+jaw*sign,neck+jaw*sign+side,head+jaw*sign+side,head+jaw*sign,cap,outward);
        const auto foot=seat+V3{sign*.10f,.008f,-.328f};
        mesh.quad(foot+jaw*.45f,foot-jaw*.45f,hip+jaw*(sign-.65f),hip+jaw*(sign+.65f),
                  navy,{0,0,-1});
        if (standing && random01(seed+8)>.25f)
            mesh.quad(shoulder,shoulder-jaw*(sign*.8f),neck+up*.39f+V3{sign*.16f,0,0},
                      neck+up*.39f+V3{sign*.23f,0,0},face,{0,0,-1});
    }
}

inline void grandstand(Art& a) {
    constexpr int rows=18;
    constexpr auto tread=[](int row) { return 294.48f+.94f*float(row)+(row>=9?2.36f:0.f); };
    constexpr auto level=[](int row) { return .44f+.42f*float(row); };
    a.cube(HonedConcrete,p(0,-.12f,321),{173,.31f,60},ice);
    a.cube(BoardConcrete,p(0,4.0f,316),{168,8.f,5.48f},ice);
    a.obstacle(p(0,4.f,316),{168,8.f,5.48f});
    a.cube(Cement,p(0,1.89f,303.64f),{168,3.8f,2.52f},ice);
    for (int section=0;section<12;++section) {
        const float x=-77.f+14.f*float(section);
        a.cube(AnodizedTrim,p(x,4.69f,302.93f),{12.18f,.084f,.09f},aqua);
        for (float dx:{-6.f,-3.f,0.f,3.f,6.f})
            a.cube(AnodizedTrim,p(x+dx,4.23f,302.93f),{.06f,.94f,.066f});
    }
    for (int row=0;row<rows;++row) {
        const auto z=tread(row),y=level(row);
        a.cube(Cement,p(0,y*.5f,z),{168,y,.941f},ice);
        a.obstacle(p(0,y*.5f,z),{168,y,.94f});
    }
    a.obstacle(p(0,1.89f,303.64f),{168,3.8f,2.52f});
    // Roof suspended from the rear line of masts, no uprights in the view.
    const auto roof=[](float x,float z) { return p(x,13.35f+(z-291.f)*.052f,z); };
    a.art.rainCover.addQuad(roof(-85,291),roof(-85,321),roof(85,321),roof(85,291));
    for (int i=0;i<=12;++i) {
        const auto x=14.f*float(i)-84.f;
        const auto mast=p(x,19.5f,317.5f);
        a.beam(BridgeSteel,p(x,0,317.5f),mast,.43f,.48f);
        a.beam(BridgeSteel,roof(x,291),roof(x,321),.39f,.46f);
        a.beam(AnodizedTrim,mast,roof(x,292),.113f,.113f);
        a.beam(AnodizedTrim,mast,roof(x,305),.091f,.091f);
        a.beam(BridgeSteel,p(x,10.05f,317.5f),roof(x,307),.27f,.27f);
        a.cube(NeutralDiffuser,p(x,19.58f,317.5f),{.48f,.17f,.52f},aqua);
        if (i==12) break;
        const float left=i==0?-85.f:x,right=i==11?85.f:x+14.f;
        const auto skin=i%2==0?cream:ice;
        a.bucket[CorrugatedMetal].quad(roof(left,291),roof(left,321),roof(right,321),roof(right,291),skin);
        a.bucket[CorrugatedMetal].quad(roof(left,291),roof(right,291),roof(right,321),roof(left,321),ice);
        a.cube(BridgeSteel,p(x+7,12.93f,291),{14,1.19f,.43f},navy);
        a.cube(NeutralDiffuser,p(x+7,12.36f,290.75f),{13.97f,.069f,.08f},i<6?aqua:orange);
        a.cube(AnodizedTrim,p(x+7,13.69f,299),{14.f,.19f,.38f},ice);
        a.cube(NeutralDiffuser,p(x+7,13.50f,299),{5.6f,.19f,.57f},cream);
        if (i%2==0) wash(a,p(x+7,13.36f,299),{0,-1,.12f},18500.f,24.f,2.45f,cream);
    }
    a.flush();
    constexpr std::array names{"NORTHSTAR","VELOX","APEX RELAY","GRAND PRIX"};
    for (int section=0;section<12;++section) {
        const auto x=-77.f+14.f*float(section);
        lettering(a,section%2?BacklitSign:NeonMint,names[section%4],p(x,12.96f,290.726f),{-1,0,0},up,.118f);
        const auto colour=section<6?aqua:orange;
        const auto id=std::string("BLOCK ")+char('A'+section);
        a.cube(White,p(x,4.33f,318.86f),{7.5f,1.35f,.2f},navy);
        lettering(a,NeutralDiffuser,id,p(x,4.33f,319),{1,0,0},up,.13f,colour);
        // Striped seat banks with half-step edge markings in each aisle.
        for(int row=0;row<rows;++row) {
            const auto z=tread(row),y=level(row);
            const auto tint=row%9==4?cream:colour;
            a.cube(White,p(x,y+.338f,z+.115f),{12.30f,.117f,.465f},tint);
            a.cube(White,p(x,y+.537f,z+.331f),{12.30f,.374f,.087f},tint);
            if (section==0) continue;
            a.cube(RibbedConcrete,p(x-7,y-.315f,z-.702f),{1.66f,.21f,.457f},ice);
            a.cube(White,p(x-7,y+.011f,z-.412f),{1.59f,.021f,.1f},yellow);
        }
        if (section!=0) for (int lower:{0,9}) {
            a.beam(AnodizedTrim,p(x-7,level(lower)+.86f,tread(lower)),
                   p(x-7,level(lower+8)+.86f,tread(lower+8)),.066f,.066f);
            for (int j:{0,4,8}) {
                const auto t=p(x-7,level(lower+j),tread(lower+j));
                a.beam(AnodizedTrim,t,t+up*.86f,.052f,.052f);
            }
        }
        if (section%3==2) a.flush(SceneryLayer::PublicSpace);
    }
    for (int section=0;section<12;++section) {
        for (int row=0;row<rows;++row) {
            for (int chair=0;chair<20;++chair) {
                const unsigned seed=19u*unsigned(360*section+20*row+chair)+9127u;
                if (random01(seed)>(section>=4 && section<=9?.73f:.43f)) continue;
                const float x=-77.f+14.f*float(section)+(float(chair)-9.5f)*.601f;
                spectator(a.bucket[White],p(x,level(row),tread(row)),seed);
            }
        }
        if (section%3==2) a.flush(SceneryLayer::PublicSpace);
    }
}

inline void concourse(Art& a) {
    // Straight approaches from the ticket concourse to the rear cross-aisle.
    // The top tread meets the 8 m deck and each flight has a level landing.
    for (float x:{-54.f,2.f,58.f}) {
        constexpr float step=(8.f-.035f)/44.f;
        constexpr float run=.346f;
        float z=318.74f;
        for (int flight=0;flight<4;++flight) {
            const float top=8.f-step*float(flight*11);
            const float length=11.f*run+1.55f;
            for (float side:{-1.f,1.f}) {
                const auto rail=p(x+side*1.52f,top+1.04f,z);
                const auto end=rail+V3{0,-11.f*step,11.f*run};
                a.beam(AnodizedTrim,rail,end,.074f,.074f);
                a.beam(AnodizedTrim,end,end+V3{0,0,1.55f},.074f,.074f);
                a.beam(AnodizedTrim,rail,rail-up*1.06f,.069f,.069f);
                a.beam(AnodizedTrim,end,end-up*1.06f,.069f,.069f);
            }
            for (int i=0;i<11;++i) {
                const float y=top-step*float(i);
                a.cube(Cement,p(x,y*.5f,z+run*(float(i)+.5f)),{3.28f,y,run},ice);
            }
            const float bottom=flight==3?.035f:top-11.f*step;
            if (flight!=3)
                a.cube(Cement,p(x,bottom*.5f,z+length-.775f),{3.28f,bottom,1.55f},ice);
            a.obstacle(p(x,top*.5f,z+length*.5f),{3.28f,top,length});
            z+=length;
        }
    }
    constexpr std::array stalls{"BREW BAR","PIZZA CLUB","TICKETS","TICKETS","PIT GRILL","TEAM STORE"};
    constexpr std::array positions{-69.f,-36.f,-10.f,10.f,36.f,69.f};
    for (unsigned i=0;i<positions.size();++i) {
        const auto x=positions[i];
        const bool ticket=std::abs(x)<12.f;
        const float z=ticket?344.f:322.f;
        const auto stripe=ticket?yellow:i%2u?aqua:orange;
        a.cube(FlutedZinc,p(x,1.58f,z),{9.15f,3.15f,4.35f},ice);
        a.cube(Charcoal,p(x,1.71f,z+2.18f),{8.f,1.56f,.071f});
        a.cube(Timber,p(x,1.03f,z+2.39f),{8.53f,.12f,.62f},cream);
        a.cube(White,p(x,3.28f,z+3.06f),{9.7f,.28f,2.4f},stripe);
        a.cube(NeutralDiffuser,p(x,3.086f,z+2.97f),{6.f,.12f,.19f},cream);
        a.cube(White,p(x,3.65f,z+4.17f),{9.7f,.94f,.21f},navy);
        lettering(a,NeutralDiffuser,stalls[i],p(x,3.65f,z+4.3f),{1,0,0},up,.104f,cream);
        a.art.rainCover.addRoof(p(x,3.42f,z+1.04f),{4.85f,0,0},{0,0,3.21f});
        a.obstacle(p(x,1.56f,z+.26f),{9.15f,3.12f,4.87f});
        wash(a,p(x,3.f,z+3.04f),{0,-1,.21f},1370.f,8.f,1.53f,cream);
        for (float dx:{-2.7f,0.f,2.7f}) {
            a.cube(ticket?CurtainGlass:Timber,p(x+dx,1.76f,z+2.24f),{2.52f,1.32f,.039f},ice);
            a.cube(SignHousing,p(x+dx+.7f,1.29f,z+2.47f),{.41f,.42f,.18f});
            a.cube(WarmDiffuser,p(x+dx+.7f,1.31f,z+2.58f),{.35f,.31f,.021f},stripe);
            if (!ticket) {
                a.cube(White,p(x+dx,2.07f,z+2.28f),{2.31f,.62f,.039f},navy);
                for (int line=0;line<4;++line)
                    a.cube(White,p(x+dx-.24f,1.89f+.117f*float(line),z+2.31f),
                           {1.f+.26f*float(line%3),.038f,.012f},line?cream:stripe);
            }
        }
        if (!ticket) for(float dx:{-5.f,0.f,5.f}) {
            const auto toe=p(x+dx,.04f,z+8.f);
            a.cyl(BridgeSteel,toe+up*.48f,{.127f,.91f,.127f});
            a.cyl(Timber,toe+up*.96f,{1.27f,.10f,1.27f},cream);
            a.cyl(RegattaCanvas,toe+up*2.35f,{3.16f,.165f,3.16f},stripe);
            a.cyl(AnodizedTrim,toe+up*1.65f,{.067f,1.34f,.067f});
            for(float side:{-1.f,1.f}) {
                a.cyl(BridgeSteel,toe+V3{0,.32f,side},{.071f,.61f,.071f});
                a.cyl(Timber,toe+V3{0,.62f,side},{.47f,.089f,.47f});
            }
            a.obstacle(toe+up*.55f,{1.32f,1.1f,2.51f});
        }
    }
    for (float side:{-1.f,1.f}) {
        const float x=side*48.96f;
        a.cube(AnodizedTrim,p(x,1.96f,345.65f),{68.74f,.109f,.13f},ice);
        a.cube(Fence,p(x,1.01f,345.65f),{68.74f,1.9f,.06f});
        for (int k=-9;k<=9;++k)
            a.cube(BridgeSteel,p(x+3.8f*float(k),1.04f,345.65f),{.11f,2.1f,.12f});
        a.obstacle(p(x,1.01f,345.65f),{68.74f,2.f,.12f});
        a.cube(Fence,p(side*5.f,1.01f,344),{.89f,1.9f,.09f});
    }
    for (int gate=-2;gate<=2;++gate) {
        const float x=2.19f*float(gate);
        a.cube(BridgeSteel,p(x,1.95f,344),{.22f,3.9f,.36f});
        a.cube(AnodizedTrim,p(x,.56f,344),{.46f,1.12f,1.4f});
        a.cube(NeutralDiffuser,p(x,1.12f,344.64f),{.29f,.19f,.17f},aqua);
        if (gate<2) a.beam(AnodizedTrim,p(x,.96f,344),p(x+1.48f,.96f,344),.086f,.086f);
    }
    a.obstacle(p(0,.64f,344),{9.26f,1.28f,1.45f});
    a.cube(White,p(0,3.52f,344),{9.26f,1.22f,.46f},navy);
    lettering(a,NeutralDiffuser,"NORTH GATE",p(0,3.54f,344.26f),{1,0,0},up,.127f);
    for (float side:{-1.f,1.f}) {
        a.cube(Cement,p(side*83.3f,.23f,333),{.36f,.51f,27},ice);
        a.obstacle(p(side*83.3f,.23f,333),{.36f,.51f,27});
        for (int k=0;k<8;++k) {
            const float z=320.5f+3.45f*float(k);
            a.cube(Steel,p(side*83.3f,1.46f,z),{.116f,2.92f,.116f});
        }
        a.cube(Fence,p(side*83.3f,1.57f,333),{.04f,2.3f,27});
    }
    a.flush();

    // Separate scan points, tripod hubs and overhead lane indicators
    // sit inside the north gate's existing blocked footprint.
    constexpr V3 out{0,0,1};
    for (int gate=-2;gate<=2;++gate) {
        const float x=2.19f*float(gate);
        venue::reader({a,p(x,.804f,344.7f),out});
        a.cube(White,p(x,.169f,344),{.477f,.193f,1.42f},navy);
        if (gate==2) break;
        a.cube(AnodizedTrim,p(x+.269f,.96f,344),{.18f,.255f,.292f},navy);
        for (float s:{-1.f,1.f})
            a.beam(AnodizedTrim,p(x+.29f,.96f,344),p(x+.59f,.27f,344+s*.55f),.065f,.066f,ice);
        a.cube(White,p(x+1.09f,2.77f,344),{1.46f,.34f,.18f},navy);
        a.cube(NeutralDiffuser,p(x+1.09f,2.76f,344.105f),{.97f,.11f,.039f},aqua);
    }
    for (float side:{-1.f,1.f}) venue::camera({a,p(side*4.38f,2.24f,344.18f),out});
    for (float x:positions) {
        const bool ticket=std::abs(x)<12.f;
        const float z=ticket?344.f:322.f;
        venue::serviceDoor({a,p(x,0,z-2.175f),out*-1.f},ticket?yellow:aqua);
        for (float side:{-1.f,1.f}) {
            venue::louvres({a,p(x+side*2.83f,1.82f,z-2.175f),out*-1.f},1.42f,1.13f);
            a.beam(AnodizedTrim,p(x+4.28f*side,2.23f,z+2.17f),
                   p(x+4.28f*side,3.15f,z+3.76f),.092f,.094f,ice);
        }
        a.cube(AnodizedTrim,p(x,2.59f,z+2.27f),{8.18f,.21f,.31f},navy);
        a.cube(White,p(x,.67f,z+2.19f),{8.46f,.153f,.07f},ticket?yellow:aqua);
        if (ticket) for (float dx:{-2.7f,0.f,2.7f})
            venue::transaction({a,p(x+dx-.28f,1.09f,z+2.265f),out});
    }
    a.flush(SceneryLayer::ArchitectureDetail);
}

inline void repairBay(Art& a,float x) {
    // All equipment stays on the apron behind the painted service box.
    a.cube(White,p(x,2.f,220.77f),{9.04f,3.98f,.15f},navy);
    a.cube(NeutralDiffuser,p(x,3.68f,220.89f),{8.85f,.10f,.13f},aqua);
    lettering(a,SignWhite,"PIT SERVICE",p(x,2.88f,220.92f),{1,0,0},up,.14f);
    a.cube(White,p(x,4.56f,222.96f),{8.73f,.79f,.24f},navy);
    lettering(a,NeutralDiffuser,"08  REPAIR",p(x,4.53f,223.11f),{1,0,0},up,.094f);
    wash(a,p(x,4.86f,222.05f),{0,-1,.81f},2980.f,12.f,3.16f,cream);
    for (float sign:{-1.f,1.f}) {
        const float tx=x+3.83f*sign;
        a.cube(White,p(tx,2.10f,222.7f),{.19f,4.18f,.22f},aqua);
        a.cube(AnodizedTrim,p(tx,4.1f,224.7f),{.18f,.2f,4.2f},ice);
        a.beam(Charcoal,p(tx,4.06f,226.69f),p(tx,1.29f,224.09f),.048f,.048f);
        a.rounded(White,p(tx,1.2f,224.09f),{.14f,.20f,.30f},orange);
        for (int i=0;i<4;++i) {
            const float y=.17f+.29f*float(i);
            a.cyl(Charcoal,p(tx-sign*.8f,y,222.06f),{.78f,.28f,.78f});
            a.cyl(White,p(tx-sign*.8f,y+.089f,222.06f),{.79f,.024f,.79f},yellow);
        }
        const float cart=x+sign*1.48f;
        a.rounded(White,p(cart,.64f,221.53f),{1.72f,1.09f,.74f},orange);
        a.cube(AnodizedTrim,p(cart,1.2f,221.53f),{1.77f,.08f,.78f});
        for (int i=0;i<5;++i) a.cube(Charcoal,p(cart,.30f+.19f*float(i),221.91f),{1.50f,.04f,.05f});
        // Rest the impact wrench on the cabinet, with the socket facing the bay.
        a.rounded(Charcoal,p(cart,1.31f,221.56f),{.19f,.14f,.34f});
        a.cube(AnodizedTrim,p(cart,1.31f,221.78f),{.095f,.095f,.13f});
        a.rounded(White,p(cart+sign*.13f,1.30f,221.49f),{.21f,.09f,.105f},aqua);
    }
}

inline void pits(Art& a) {
    // The paint is a single pass on the same datum as the pit-lane tarmac.
    a.cube(CircuitApron,p(0,-.078f,195),{144,.20f,60},ice);
    a.cube(HonedConcrete,p(0,2.57f,205.14f),{139.8f,5.14f,30.77f},cream);
    a.obstacle(p(0,2.57f,205.41f),{140,5.14f,31.25f});
    a.cube(Roof,p(0,5.22f,206),{141,.39f,34},ice);
    a.cube(NeonMint,p(0,5.12f,223),{141,.51f,.21f},aqua);
    a.art.rainCover.addRoof(p(0,5.44f,206),{70.5f,0,0},{0,0,17});
    for (unsigned bay=0;bay<14;++bay) {
        const float x=-65.f+10.f*float(bay);
        const auto colour=bay%6u<2u?aqua:bay%6u<4u?orange:yellow;
        const auto id=(bay<9u?"0":"")+std::to_string(bay+1);
        a.cube(Charcoal,p(x,2.12f,220.56f),{9.29f,4.13f,.19f});
        if (bay==7) repairBay(a,x);
        else a.cube(CorrugatedMetal,p(x-.67f,2.02f,220.682f),{7.57f,3.81f,.076f},ice);
        a.cube(White,p(x+3.82f,1.29f,220.679f),{1.13f,2.48f,.08f},navy);
        a.cube(DisplayGlass,p(x+3.82f,1.64f,220.73f),{.78f,.69f,.04f},ice);
        a.cube(White,p(x+3.83f,3.43f,220.71f),{1.35f,1.16f,.13f},colour);
        lettering(a,SignBlack,id,p(x+3.83f,3.43f,220.80f),{1,0,0},up,.099f);
        a.cube(White,p(x,4.54f,220.78f),{9.94f,.78f,.31f},navy);
        a.cube(White,p(x-4.02f,4.54f,220.96f),{1.82f,.75f,.07f},colour);
        lettering(a,SignWhite,id,p(x-4.02f,4.55f,221.03f),{1,0,0},up,.085f);
        constexpr std::array teams{"MERIDIAN","VELOCITY","COAST RACING","ATLAS","CARBON LAB","VORTEX","ORCHARD"};
        lettering(a,bay==7?NeonHoney:BacklitSign,bay==7?"SERVICE":teams[bay/2],p(x+.82f,4.54f,220.97f),{1,0,0},up,.075f);
        const auto stripe=bay%6u<2u?NeonMint:bay%6u<4u?NeonRose:NeonHoney;
        // Garage rolling-door runners, inspection handles, illuminated stall
        // index and the overhead air/electric service reels.
        for (float side:{-1.f,1.f}) {
            if (bay!=7) {
                a.cube(AnodizedTrim,p(x-.67f+side*3.84f,2.01f,220.77f),{.108f,3.95f,.18f},ice);
                a.cube(Charcoal,p(x-.67f+side*2.88f,.76f,220.77f),{.46f,.092f,.093f});
            }
            const auto feed=p(x+side*3.94f,4.65f,222.39f);
            a.beam(AnodizedTrim,feed,feed+up*.51f,.12f,.10f);
            a.rounded(PressedSteel,feed,{.67f,.55f,.39f},navy);
            a.cube(stripe,feed+V3{0,0,.22f},{.43f,.13f,.073f});
        }
        a.cube(stripe,p(x,5.19f,223.16f),{9.39f,.165f,.049f});
        a.cube(NeutralDiffuser,p(x,4.98f,222.05f),{6.34f,.14f,.39f},ice);
        if (bay%2u==0u) wash(a,p(x,4.86f,222.05f),{0,-1,.69f},2070.f,12.f,2.91f,cream);
        if (bay!=7) for (float offset:{-2.f,-.67f,.66f,1.99f})
            a.cube(MetroGlass,p(x-.67f+offset,2.02f,220.745f),{1.14f,.48f,.053f});
    }
    for(int i=0;i<=14;++i)
        a.cube(RibbedConcrete,p(float(i)*10.f-70.f,2.15f,220.73f),{.55f,4.30f,.58f},ice);
    // Glazed hospitality gallery and a recessed winners' terrace.
    for(float side:{-1.f,1.f}) {
        const auto x=side*37.f;
        a.cube(Stucco,p(x,7.36f,204),{51,4.1f,24},ice);
        a.cube(MetroGlass,p(x,7.71f,216.14f),{50.47f,2.93f,.34f},ice);
        a.cube(Roof,p(x,9.52f,205.5f),{53,.38f,28.5f},cream);
        a.cube(White,p(x,9.39f,219.86f),{53,.89f,.24f},navy);
        lettering(a,NeutralDiffuser,side<0?"PADDOCK CLUB":"NORTHSTAR HOSPITALITY",
                  p(x,9.38f,220.01f),{1,0,0},up,.103f);
        a.cube(AnodizedTrim,p(x,6.52f,222.64f),{51,.087f,.083f});
        for (int i=-10;i<=10;++i) {
            const float column=x+float(i)*2.5f;
            a.cube(AnodizedTrim,p(column,7.68f,216.36f),{.119f,2.98f,.15f});
            a.cube(AnodizedTrim,p(column,5.97f,222.64f),{.063f,1.10f,.063f});
        }
        // Tall rear bay for each team truck and paired rooftop ventilation units.
        for(int i=-2;i<=2;++i){
            const auto dx=x+float(i)*10.f;
            a.cube(CorrugatedMetal,p(dx,2.21f,189.67f),{7.75f,4.21f,.23f},ice);
            a.cube(AnodizedTrim,p(dx,10.18f,198),{4.6f,.95f,2.63f},ice);
            for (float offset:{-1.09f,1.09f})
                a.cyl(Charcoal,p(dx+offset,10.67f,198),{1.61f,.09f,1.61f});
        }
    }
    a.cube(FlutedZinc,p(0,13.4f,203),{18.1f,16.3f,20.1f},cream);
    for (int floor=0;floor<4;++floor) {
        const float y=8.05f+4.14f*float(floor);
        const float width=floor==3?22.f:18.8f;
        a.cube(MetroGlass,p(0,y,203.46f),{width,2.70f,21.57f},ice);
        for (int i=-4;i<=4;++i) {
            a.cube(AnodizedTrim,p(float(i)*width*.116f,y,214.32f),{.109f,2.73f,.18f});
            if (i<4 && (i+floor+4)%3!=0) {
                const float pane=(float(i)+.5f)*width*.116f;
                a.cube(floor%2?InteriorCool:InteriorWarm,p(pane,y+.96f,214.272f),
                    {width*.081f,.082f,.044f},ice);
                a.cube(PressedSteel,p(pane,y-.84f,214.278f),{width*.111f,.23f,.053f},navy);
                a.cube(floor==3?NeonMint:NeutralDiffuser,p(pane-.27f,y-.56f,214.275f),
                    {.53f,.22f,.048f},{.16f,.38f,.46f,1});
            }
        }
        a.cube(BridgeSteel,p(0,y+1.51f,203.58f),{width+.93f,.36f,22.69f});
        a.cube(NeutralDiffuser,p(0,y+1.52f,214.97f),{width+.93f,.12f,.12f},floor==3?orange:aqua);
    }
    a.cube(White,p(0,22.87f,213.93f),{18,1.63f,.41f},navy);
    lettering(a,NeonMint,"RACE CONTROL",p(0,22.88f,214.17f),{1,0,0},up,.174f);
    for (float x:{-7.f,7.f}) {
        a.cyl(AnodizedTrim,p(x,25.89f,198),{.14f,8.05f,.14f});
        a.cyl(AmberLamp,p(x,29.99f,198),{.25f,.28f,.25f},orange);
    }
    a.cube(White,p(0,7.12f,216.25f),{15,3.46f,.16f},navy);
    lettering(a,SignWhite,"NORTHSTAR",p(0,8.04f,216.38f),{1,0,0},up,.15f);
    for(int place=1;place<=3;++place) {
        const float x=place==1?0.f:place==2?-2.34f:2.34f,h=1.38f-.22f*float(place);
        a.cube(White,p(x,5.416f+h*.5f,219.7f),{2.27f,h,1.64f},place==1?orange:aqua);
        lettering(a,SignBlack,std::to_string(place),p(x,5.42f+h*.5f,220.55f),{1,0,0},up,.075f);
    }
    a.flush();

    // Small fittings stay on the building side of the pit lane. Split
    // front and freight facades so the near meshes can cull independently.
    for (unsigned bay=0;bay<14;++bay) {
        const float x=-65.f+10.f*float(bay);
        constexpr V3 out{0,0,1};
        if (bay!=7) {
            venue::shutter({a,p(x-.67f,.116f,220.72f),out},7.57f,yellow);
            for (float y:{1.73f,2.31f})
                a.cube(AnodizedTrim,p(x-.67f,y,220.752f),{5.29f,.064f,.059f},navy);
        }
        const venue::Face door{a,p(x+3.82f,0,220.72f),out};
        door.box(AnodizedTrim,.32f,1.02f,.049f,{.31f,.066f,.104f},ice);
        door.plate(White,0,.24f,.013f,1.03f,.32f,ice);
        // Fire point and recessed call station on each pair of bays.
        if (bay%2u==0u) {
            const venue::Face pier{a,p(x+5.f,0,221.02f),out};
            pier.box(White,0,1.15f,.047f,{.46f,.89f,.119f},orange);
            pier.plate(White,0,1.17f,.113f,.34f,.66f,navy);
            pier.plate(White,0,1.13f,.119f,.16f,.41f,orange);
            pier.plate(White,0,1.38f,.119f,.18f,.071f,cream);
            venue::reader({a,p(x+5.f,1.96f,221.02f),out});
        }
        if (bay==6 || bay==13) a.flush(SceneryLayer::ArchitectureDetail);
    }

    for (float side:{-1.f,1.f}) {
        const float x=side*37.f;
        const V3 out{0,0,-1};
        for (int i=-2;i<=2;++i) {
            const auto dx=x+10.f*i;
            const venue::Face door{a,p(dx,.105f,189.555f),out};
            venue::shutter(door,7.75f,yellow);
            door.box(AnodizedTrim,0,4.27f,.019f,{8.04f,.193f,.37f},navy);
            door.plate(NeutralDiffuser,0,4.27f,.211f,2.83f,.096f,cream);
            for (int pane=-2;pane<=2;++pane) {
                door.plate(White,pane*1.35f,2.04f,.011f,1.186f,.583f,navy);
                door.plate(White,pane*1.35f,2.04f,.019f,1.064f,.46f,{.16f,.32f,.38f,1});
            }
            venue::louvres({a,p(dx,7.66f,192.f),out},6.04f,1.76f);
            venue::louvres({a,p(dx,10.18f,196.685f),out},4.18f,.78f);
            for (float offset:{-1.09f,1.09f})
                for (float angle:{0.f,1.5708f})
                    a.cube(AnodizedTrim,p(dx+offset,10.739f,198),{1.65f,.059f,.087f},ice,angle);
        }
        venue::serviceDoor({a,p(side*66.06f,.022f,189.755f),out},aqua);
        for (float z:{195.f,203.f,211.f})
            venue::louvres({a,p(side*69.90f,2.99f,z),{side,0,0}},4.18f,1.59f);
        a.flush(SceneryLayer::ArchitectureDetail);
    }
    for(unsigned bay=0;bay<14;++bay) {
        const float x=-65.f+10.f*float(bay);
        const auto id=(bay<9u?"0":"")+std::to_string(bay+1);
        for (float d:{-1.f,1.f}) {
            a.cube(RoadPaint,p(x,.039f,225.33f+d*1.83f),{7.39f,.007f,.13f},cream);
            a.cube(RoadPaint,p(x+d*3.63f,.039f,225.33f),{.13f,.007f,3.53f},cream);
        }
        a.cube(RoadPaint,p(x+1.42f,.039f,225.33f),{.16f,.007f,2.95f},yellow);
        lettering(a,SignWhite,id,p(x-1.85f,.041f,225.33f),{0,0,1},{1,0,0},.171f);
    }
    a.flush(SceneryLayer::PublicSpace);
}

inline void pitWall(Art& a) {
    // The grid and pit lane share a start line. Keep both tapered ends clear,
    // with an opening for the gantry foot and access to the timing stations.
    for (const auto& span:std::array{std::pair{-86.f,54.69f},std::pair{57.31f,86.f}}) {
        const float width=span.second-span.first;
        const float x=(span.first+span.second)*.5f;
        a.cube(HonedConcrete,p(x,.56f,247.f),{width,1.20f,.75f},ice);
        a.cube(BridgeSteel,p(x,1.18f,247.f),{width,.08f,.80f},navy);
        a.obstacle(p(x,.59f,247.f),{width,1.27f,.80f});
        for (float post=span.first+1.f;post<span.second-1.f;post+=4.f)
            a.cube(AnodizedTrim,p(post,1.62f,247.f),{.08f,.90f,.08f},ice);
        a.cube(BridgeSteel,p(x,2.06f,247.f),{width,.072f,.072f},ice);
    }
    for (float x:{-64.f,-38.f,-12.f,14.f,40.f,70.f}) {
        a.cube(White,p(x,.59f,247.39f),{16.f,.99f,.035f},navy);
        a.cube(White,p(x,.136f,247.42f),{16.f,.085f,.029f},aqua);
        lettering(a,SignWhite,"NORTHSTAR   /   MOTOR PARK",p(x,.63f,247.44f),{1,0,0},up,.087f,cream);
        for (float end:{-3.85f,3.85f}) {
            a.cube(BridgeSteel,p(x+end,1.85f,245.5f),{.12f,3.7f,.12f},navy);
            a.beam(AnodizedTrim,p(x+end,2.61f,245.5f),p(x+end,3.61f,246.77f),.085f,.085f,ice);
        }
        a.cube(BridgeSteel,p(x,3.68f,245.68f),{8.18f,.18f,2.32f},navy);
        a.cube(White,p(x,3.64f,246.85f),{8.18f,.21f,.08f},aqua);
        a.cube(HonedConcrete,p(x,1.23f,245.65f),{7.86f,.13f,.80f},ice);
        for (int j=-2;j<=2;++j) {
            a.cube(Charcoal,p(x+1.35f*j,1.61f,245.72f),{1.13f,.63f,.16f},navy);
            a.cube(NeutralDiffuser,p(x+1.35f*j,1.61f,245.63f),{1.03f,.52f,.03f},{.16f,.32f,.41f,1});
        }
        a.obstacle(p(x,1.8f,245.68f),{8.18f,3.75f,2.32f});
    }
    a.flush();
}

inline void startGantry(Art& a) {
    // Towers sit beyond both white lines. The lowest suspended part is
    // the timing light housing at 6.93 m above the track datum.
    for (float z:{247.f,273.f}) {
        a.cube(HonedConcrete,p(56,.59f,z),{2.57f,1.18f,1.14f},ice);
        a.obstacle(p(56,4.87f,z),{2.57f,9.74f,1.14f});
        for (float side:{-1.f,1.f})
            a.cube(BridgeSteel,p(56+side*.96f,5.45f,z),{.29f,8.64f,.35f},ice);
        for (int i=0;i<5;++i) {
            const float dx=i%2==0?.97f:-.97f;
            const float y=1.12f+1.66f*float(i);
            a.beam(AnodizedTrim,p(56+dx,y,z),p(56-dx,y+1.66f,z),.19f,.19f,ice);
        }
    }
    for (float sign:{-1.f,1.f}) {
        const float side=56.f+sign*1.12f;
        a.cube(White,p(side,9.07f,260),{.156f,2.06f,26.24f},navy);
        a.cube(NeonMint,p(side+sign*.087f,8.14f,260),{.045f,.17f,26.24f},aqua);
        const auto forward=V3{0,0,-sign};
        lettering(a,BacklitSign,"NORTHSTAR MOTOR PARK",p(side+sign*.11f,9.15f,260),
                  forward,up,.181f,cream);
        for (float margin:{-1.f,1.f}) {
            for (int i=0;i<8;++i) {
                for (int j=0;j<4;++j) {
                    const auto square=(i+j)%2==0?cream:orange;
                    a.cube(White,p(side+sign*.103f,8.52f+.389f*float(j),260.f+margin*(9.28f+.42f*float(i))),
                           {.04f,.36f,.394f},square);
                }
            }
        }
        for (float y:{8.06f,10.06f}) a.cube(BridgeSteel,p(56+sign*.96f,y,260),{.24f,.32f,26.29f});
    }
    for (int i=0;i<13;++i) {
        const auto first=247.f+float(i)*2.f;
        const float dx=i%2==0?.96f:-.96f;
        for(float y:{8.06f,10.06f})
            a.beam(AnodizedTrim,p(56+dx,y,first),p(56-dx,y,first+2.f),.13f,.13f);
    }
    for (float dz:{-7.5f,7.5f}) {
        a.cube(NeutralDiffuser,p(56,8.05f,260+dz),{.82f,.16f,3.8f});
        auto light=stripLight(p(56,7.9f,260+dz),{0,-1,0},{0,0,1.84f},.12f,9100.f,18.f,.48f,1.1f,ice);
        addTrackSpotlight(a,light);
    }
    // Unlit twin lenses. These fixtures never suggest a stop on the live course.
    for (int lane=0;lane<5;++lane) {
        const float z=258.46f+.77f*float(lane);
        a.cube(Charcoal,p(55.1f,7.51f,z),{.36f,1.16f,.66f});
        for (float y:{7.24f,7.75f}) {
            const auto lens=p(54.9f,y,z);
            const auto radial=[&](int i) {
                const float angle=float(i)*.523598776f;
                return lens+V3{0,.197f*std::cos(angle),.197f*std::sin(angle)};
            };
            for (int i=0;i<12;++i)
                a.bucket[White].triangle(lens,radial(i),radial(i+1),{.19f,.015f,.014f,1},{-1,0,0});
            a.cube(Charcoal,lens+V3{-.105f,.212f,0},{.26f,.046f,.46f});
        }
    }
    a.flush();

    // Timing optics and access panels on the gantry towers, clear of the track.
    for (float z:{247.f,273.f}) for (float side:{-1.f,1.f}) {
        const V3 out{side,0,0};
        venue::camera({a,p(56+side*1.105f,5.86f,z),out});
        venue::louvres({a,p(56+side*1.285f,.62f,z),out},.72f,.67f);
        for (float y:{1.28f,1.58f,1.88f})
            a.cube(White,p(56+side*.96f,y,z),{.31f,.109f,.37f},yellow);
    }
    a.flush(SceneryLayer::ArchitectureDetail);
}
} // namespace northstar_venue

inline void northstarFacilities(Art& a) {
    northstar_venue::grandstand(a);
    northstar_venue::concourse(a);
    northstar_venue::pits(a);
    northstar_venue::pitWall(a);
    northstar_venue::startGantry(a);
}

} // namespace relay::scenery
