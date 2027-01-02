#pragma once

#include "salvage_rows.hpp"
#include "mesh_lettering.hpp"
#include <string_view>

namespace relay::scenery::salvage {
inline constexpr V3 up{0,1,0},into{1,0,0},along{0,0,1};
inline constexpr Color cream{.98f,.91f,.72f},safety{1.f,.55f,.027f},tar{.058f,.06f,.067f},
    oxide{.44f,.152f,.064f},zinc{.43f,.47f,.48f},blue{.045f,.385f,.427f},red{.69f,.131f,.045f};

template<class A>
void fence(A& a,const Site& yard) {
    // Steel sheets, continuous top rail, concrete toe and rusty pilasters.
    // Collision follows the five runs exactly, including the open gate.
    using namespace salvage_sites;
    const auto run=[&](V3 p,V3 dir,float span,unsigned seed) {
        const auto size=[&](float w,float h,float t) {
            return std::abs(dir.x)>.5f?V3{w,h,t}:V3{t,h,w};
        };
        const V3 mid=p+dir*(span*.5f);
        const int n=int(std::ceil(span/3.5f));
        const float width=span/float(n);
        a.cube(BoardConcrete,mid+up*.16f,size(span,.39f,.35f),zinc);
        a.cube(BridgeSteel,mid+up*2.15f,size(span,.095f,.18f),tar);
        a.obstacle(mid+up*1.1f,size(span,2.2f,.31f));
        for (int i=0;i<n;++i) {
            const float age=random01(seed+unsigned(i)*227u);
            const auto corner=p+dir*(float(i)*width);
            const auto tint=age<.13f?oxide:colored(yard.harbor?Color{.34f,.45f,.46f}:Color{.426f,.36f,.274f},.62f+age*.64f);
            a.cube(CorrugatedMetal,corner+dir*(width*.5f)+up*1.26f,size(width,1.88f,.085f),tint);
            a.cube(WeatheredMetal,corner+up*1.15f,{.16f,2.36f,.16f},age<.4f?oxide:zinc);
        }
    };
    run(yard.at(depth,0,-halfLength),along,halfLength*2.f,yard.seed);
    for (float side:{-1.f,1.f}) {
        const unsigned seed=yard.seed+(side<0.f?320u:600u);
        run(yard.at(0,0,side*halfLength),into,depth,seed);
        run(yard.at(0,0,side*gateHalf),along*side,halfLength-gateHalf,seed+100u);
    }
}

template<class A>
void entrance(A& a,const Site& yard) {
    using namespace salvage_sites;
    const auto at=[&](float x,float y,float z){ return yard.at(x,y,z); };
    const Color brand=yard.harbor?blue:red;
    const auto label=[&](V3 p,V3 face,std::string_view text,float w,float h) {
        const float scale=std::min(w/relay::art::signWidth(text),h/7.f);
        lettering(a,NeutralDiffuser,text,p,rf::cross(up,face),up,scale,cream);
    };
    for (float d:{-1.f,1.f}) {
        const float z=d*gateHalf;
        a.cube(BridgeSteel,at(0,2.7f,z),{.46f,5.4f,.46f},tar);
        a.cube(BoardConcrete,at(0,.54f,z),{.84f,1.08f,.84f},zinc);
        a.obstacle(at(0,2.7f,z),{.84f,5.4f,.84f});
        a.cube(AmberLamp,at(-.298f,2.65f,z),{.18f,.31f,.21f},safety);
        // Rolled-back gate leaves sit inside the fence.
        for (float y:{.22f,2.31f})
            a.cube(BridgeSteel,at(.35f,y,z+d*2.5f),{.16f,.16f,5.1f},brand);
        for (int i=0;i<16;++i)
            a.cube(BridgeSteel,at(.35f,1.26f,z+d*float(i)/3.f),{.09f,2.18f,.09f},tar);
        a.beam(BridgeSteel,at(.27f,.25f,z),at(.27f,2.28f,z+5.f*d),.14f,.12f,brand);
        a.obstacle(at(.35f,1.16f,z+d*2.5f),{.22f,2.32f,5.f});
        // Cantilever gate. Keep the drive units on the fenced side of each
        // pier so the existing swept opening and turn-in stay usable.
        a.cube(Galvanized,at(.39f,.093f,z+2.67f*d),{.21f,.09f,5.25f},zinc);
        a.cube(PressedSteel,at(.50f,.43f,z+.74f*d),{.54f,.64f,.78f},brand);
        a.cube(BridgeSteel,at(.50f,.76f,z+.74f*d),{.62f,.075f,.87f},tar);
        for (float dz:{1.36f,4.52f}) {
            const auto shoe=at(.35f,.185f,z+dz*d);
            a.cube(WeatheredMetal,shoe,{.33f,.21f,.40f},oxide);
            a.beam(BridgeSteel,shoe+up*.07f,shoe+up*.61f+along*(d*.47f),.1f,.1f,zinc);
        }
        for (float y:{1.12f,2.38f,2.91f,4.1f})
            a.cube(Galvanized,at(0,y,z),{.54f,.086f,.54f},zinc);
        // Striped plinth, access reader and protective hood over the beacon.
        for (float y:{.25f,.54f,.83f})
            a.cube(White,at(-.427f,y,z),{.031f,.133f,.80f},safety);
        a.cube(AnodizedTrim,at(-.325f,1.61f,z),{.215f,.78f,.39f},tar);
        a.cube(Glass,at(-.439f,1.78f,z),{.022f,.21f,.29f},blue);
        a.cube(NeutralDiffuser,at(-.453f,1.85f,z),{.018f,.033f,.21f},cream);
        for (int i=0;i<3;++i) for (int j=-1;j<=1;++j)
            a.cube(PressedSteel,at(-.449f,1.35f+.103f*i,z+.097f*j),{.05f,.064f,.068f},zinc);
        a.cube(BridgeSteel,at(-.34f,2.86f,z),{.40f,.066f,.42f},tar);
        for (float k:{-.13f,.13f})
            a.cube(BridgeSteel,at(-.399f,2.66f,z+k),{.037f,.38f,.04f},tar);
        // Bracing and cameras project out over the gate leaves only.
        a.beam(BridgeSteel,at(0,3.39f,z),at(0,4.47f,z+1.02f*d),.16f,.19f,oxide);
        const auto lens=at(-.87f,3.52f,z);
        a.beam(Galvanized,at(-.16f,3.17f,z),lens+V3{.24f,.13f,0},.091f,.091f,zinc);
        a.beam(PressedSteel,lens,lens+V3{.54f,.20f,0},.24f,.22f,cream);
        a.cube(Charcoal,lens-V3{.047f,0,0},{.095f,.15f,.17f},tar);
        const float post=d*4.4f;
        a.cyl(BridgeSteel,at(-1.35f,.59f,post),{.31f,1.18f,.31f},tar);
        for (float y:{.31f,.67f,1.03f})
            a.cyl(White,at(-1.35f,y,post),{.319f,.17f,.319f},safety);
        a.obstacle(at(-1.35f,.59f,post),{.31f,1.18f,.31f});
    }
    a.cube(BridgeSteel,at(0,5.31f,0),{.60f,1.88f,12.2f},tar);
    for (float d:{-1.f,1.f}) {
        a.cube(White,at(d*.31f,5.31f,0),{.045f,1.63f,11.93f},brand);
        for (float h:{4.61f,6.01f}) a.cube(White,at(d*.345f,h,0),{.04f,.05f,11.75f},cream);
    }
    label(at(-.35f,5.31f,0),into*-1.f,yard.harbor?"SOUTHHAVEN SALVAGE":"NORTHSTAR BREAKERS",11.3f,1.09f);
    label(at(.35f,5.31f,0),into,"EXIT   /   GIVE WAY",10.f,1.08f);
    a.cube(WarmDiffuser,at(0,4.34f,0),{.34f,.09f,3.8f},cream);
    for (float z:{-4.33f,0.f,4.33f}) {
        a.beam(Galvanized,at(0,6.21f,z),at(-.96f,6.59f,z),.088f,.1f,zinc);
        a.cube(BridgeSteel,at(-.96f,6.57f,z),{.45f,.17f,1.18f},tar);
        a.cube(WarmDiffuser,at(-.94f,6.47f,z),{.35f,.054f,.99f},cream);
    }
    a.cube(White,at(-.17f,1.48f,-8.13f),{.125f,1.39f,4.3f},safety);
    a.cube(BridgeSteel,at(-.244f,1.48f,-8.13f),{.041f,1.21f,4.09f},tar);
    label(at(-.28f,1.75f,-8.13f),into*-1.f,"CHECK IN",3.7f,.45f);
    label(at(-.28f,1.18f,-8.13f),into*-1.f,"AT OFFICE",3.5f,.34f);
    a.cube(White,at(-.17f,1.55f,13.7f),{.125f,1.2f,6.6f},tar);
    label(at(-.25f,1.55f,13.7f),into*-1.f,"P   VISITORS",6.2f,.88f);
    // Stalls face the fence. Leave a full turning lane behind them and
    // reserve the centre of the driveway for traffic in both directions.
    const auto line=[&](V3 p,float w,float length,Color c) {
        const auto u=into*(w*.5f),v=along*(length*.5f);
        p.y+=.043f;
        a.bucket[RoadPaint].quad(p-u-v,p-u+v,p+u+v,p+u-v,c,up);
    };
    for (int i=0;i<spaces;++i) {
        const auto p=yard.bay(i);
        line(p-along*(bayWidth*.5f),bayDepth,.118f,cream);
        line(p+into*(bayDepth*.5f),.125f,bayWidth,cream);
        a.cube(BoardConcrete,p+V3{2.1f,.075f,0},{.21f,.15f,1.85f},safety);
        const char number[]{char('1'+i),0};
        lettering(a,RoadPaint,number,p+V3{-1.76f,.052f,0},along,into,.12f,cream);
        a.art.parkingBays.push_back({p,into,bayWidth-.12f,bayDepth-.25f,
            yard.seed+unsigned(i)*7193u,false});
    }
    line(yard.bay(spaces-1)+along*(bayWidth*.5f),bayDepth,.118f,cream);
    for (int i=0;i<18;++i)
        line(at(-10.f+float(i)*4.3f,0,0),1.85f,.14f,safety);
    for (float d:{-1.f,1.f}) line(at(-2.2f*d,0,d*2.22f),.33f,3.82f,cream);
    for (float z:{-28.15f,28.15f}) for (int k=0;k<14;++k)
        line(at(5.f+float(k)*4.26f,0,z),1.33f,.115f,cream);
}

template<class A>
void receiving(A& a,const Site& yard) {
    const auto at=[&](float x,float y,float z){ return yard.at(x,y,z); };
    const Color brand=yard.harbor?blue:red;
    // Weigh house and covered service counter, just inside the gate.
    const auto solid=[&](Finish finish,V3 center,V3 size,Color tint) {
        a.cube(finish,center,size,tint);
        a.obstacle(center,size);
    };
    solid(CorrugatedMetal,at(5.85f,1.52f,-11.6f),{7.3f,3.04f,5.5f},cream);
    a.cube(BoardConcrete,at(5.85f,.22f,-11.6f),{7.45f,.48f,5.65f},zinc);
    a.cube(BridgeSteel,at(5.85f,3.1f,-11.23f),{8.f,.26f,6.78f},brand);
    a.cube(White,at(5.85f,3.73f,-9.f),{6.f,1.f,.19f},tar);
    lettering(a,NeutralDiffuser,"PARTS",at(5.85f,3.73f,-8.89f),into,up,.094f,cream);
    for (float x:{3.38f,4.87f,6.36f}) {
        a.cube(BridgeSteel,at(x,1.79f,-8.83f),{1.49f,1.43f,.12f},tar);
        a.cube(Glass,at(x,1.79f,-8.76f),{1.36f,1.27f,.045f},blue);
    }
    a.cube(BridgeSteel,at(4.87f,1.09f,-8.65f),{4.75f,.088f,.55f},zinc);
    a.cube(White,at(8.15f,1.16f,-8.76f),{1.27f,2.38f,.2f},brand);
    a.cube(Glass,at(8.15f,1.72f,-8.64f),{.97f,.88f,.055f},zinc);
    a.cube(BridgeSteel,at(8.56f,.95f,-8.6f),{.1f,.32f,.11f},tar);
    a.cube(WarmDiffuser,at(5.1f,2.945f,-8.24f),{3.7f,.06f,.18f},cream);
    a.cube(BridgeSteel,at(7.74f,3.54f,-12.1f),{1.88f,.68f,1.38f},zinc);
    for (int i=0;i<6;++i)
        a.cube(Charcoal,at(7.74f,3.88f,-12.6f+float(i)*.19f),{1.4f,.02f,.093f},tar);
    // Drainage, fascia supports and a caged roof exhaust on the weigh house.
    a.cube(Galvanized,at(5.85f,3.18f,-7.821f),{8.12f,.117f,.15f},zinc);
    for (float x:{2.42f,9.28f}) {
        a.beam(BridgeSteel,at(x,2.37f,-8.83f),at(x,2.99f,-7.93f),.099f,.097f,tar);
        a.cube(BridgeSteel,at(x,1.69f,-14.365f),{.132f,2.87f,.136f},tar);
        for (float y:{.63f,2.26f})
            a.cube(Galvanized,at(x,y,-14.375f),{.17f,.09f,.18f},zinc);
    }
    a.cube(BridgeSteel,at(3.75f,3.35f,-12.97f),{.96f,.29f,.96f},tar);
    a.cyl(Galvanized,at(3.75f,3.91f,-12.97f),{.55f,.91f,.55f},zinc);
    for (float y:{4.18f,4.33f,4.48f})
        a.cyl(WeatheredMetal,at(3.75f,y,-12.97f),{.79f,.072f,.79f},tar);
    // Street-side dispatch window with a sun visor, number board and meter.
    a.cube(BridgeSteel,at(2.16f,1.83f,-11.03f),{.17f,1.31f,2.97f},tar);
    a.cube(Glass,at(2.06f,1.83f,-11.03f),{.055f,1.18f,2.84f},blue);
    for (float z:{-11.49f,-10.57f})
        a.cube(Galvanized,at(2.017f,1.83f,z),{.078f,1.24f,.067f},zinc);
    a.cube(PressedSteel,at(1.94f,2.56f,-11.03f),{.68f,.098f,3.24f},brand);
    a.cube(BridgeSteel,at(2.157f,.8f,-11.03f),{.13f,.58f,2.96f},tar);
    lettering(a,SignWhite,yard.harbor?"DOCK 01":"TRACK 02",at(2.075f,.81f,-11.03f),along,up,.048f,cream);
    a.cube(PressedSteel,at(2.088f,1.43f,-13.36f),{.28f,.85f,.61f},zinc);
    a.cube(Charcoal,at(1.938f,1.57f,-13.36f),{.045f,.22f,.43f},tar);
    for (float z:{-13.51f,-13.27f})
        a.cube(Galvanized,at(2.157f,2.41f,z),{.071f,1.13f,.071f},zinc);
    // Front service counter, ticket tray, kick plate and panel hinges.
    for (float x:{3.38f,4.87f,6.36f}) {
        a.cube(AnodizedTrim,at(x,2.12f,-8.723f),{1.4f,.063f,.056f},tar);
        a.cube(BridgeSteel,at(x,1.15f,-8.57f),{.73f,.049f,.37f},tar);
        a.cube(White,at(x,1.183f,-8.6f),{.32f,.026f,.22f},cream);
    }
    a.cube(Galvanized,at(8.15f,.26f,-8.638f),{1.15f,.33f,.057f},zinc);
    for (float y:{.47f,1.94f})
        a.cube(BridgeSteel,at(7.547f,y,-8.646f),{.12f,.24f,.073f},tar);
    a.cube(White,at(8.15f,2.625f,-8.78f),{1.5f,.389f,.168f},tar);
    lettering(a,SignWhite,"OFFICE",at(8.15f,2.625f,-8.68f),into,up,.036f,cream);
    // Parts bins, rims, used tyres and drums share the office service strip.
    for (int i=0;i<6;++i) {
        const float x=10.6f+float(i%3)*1.12f,z=-10.f-float(i/3)*1.25f;
        const int count=3+int((yard.seed+unsigned(i)*7u)%5u);
        for (int j=0;j<count;++j) {
            const V3 hub=at(x+.11f*random01(yard.seed+unsigned(j)),.115f+float(j)*.23f,z);
            a.cyl(Rubber,hub,{.92f,.223f,.92f},zinc);
            if (j==count-1) {
                a.cyl(WeatheredMetal,hub+up*.112f,{.6f,.027f,.6f},i%2?zinc:oxide);
                a.cyl(Charcoal,hub+up*.13f,{.41f,.018f,.41f},tar);
            }
        }
        const float h=.23f*float(count);
        a.obstacle(at(x,h*.5f,z),{.91f,h,.91f});
    }
    for (int i=0;i<4;++i) {
        const auto p=at(10.73f+float(i)*.81f,0,-13.68f);
        a.cyl(WeatheredMetal,p+up*.49f,{.698f,.98f,.698f},i%2?red:safety);
        for (const float h:{.27f,.72f,.96f})
            a.cyl(BridgeSteel,p+up*h,{.714f,.048f,.714f},zinc);
        a.obstacle(p+up*.49f,{.69f,.98f,.69f});
    }
    // A chain hoist above a stripped parts pallet. Keep it well clear of
    // both cross aisles. The columns and the pallet are individual solids.
    const float x=8.f,z=-19.5f;
    const Color gantry=yard.harbor?safety:red;
    for (float d:{-1.f,1.f}) {
        const float leg=x+d*5.25f;
        solid(BridgeSteel,at(leg,.17f,z),{.91f,.34f,4.9f},tar);
        solid(BridgeSteel,at(leg,3.35f,z),{.42f,6.7f,.42f},gantry);
        for (float e:{-1.f,1.f})
            a.beam(BridgeSteel,at(leg,.31f,z+e*2.15f),at(leg,3.75f,z),.23f,.23f,gantry);
        for (float h:{.68f,1.3f,1.92f})
            a.cube(White,at(leg,h,z),{.43f,.3f,.43f},tar);
    }
    a.cube(BridgeSteel,at(x,6.85f,z),{12.f,.57f,.7f},gantry);
    a.cube(BridgeSteel,at(x,6.49f,z),{12.f,.16f,.98f},tar);
    a.cube(BridgeSteel,at(x,6.2f,z),{1.77f,.88f,1.23f},oxide);
    for (float d:{-1.f,1.f}) {
        a.beam(BridgeSteel,at(x+d*.59f,5.8f,z),at(x+d*.16f,3.52f,z),.052f,.052f,tar);
        a.beam(BridgeSteel,at(x,3.44f,z),at(x+d*1.03f,2.47f,z),.068f,.068f,tar);
    }
    a.cube(White,at(x,3.49f,z),{.49f,.41f,.48f},safety);
    solid(Timber,at(x,.23f,z),{4.19f,.46f,2.39f},oxide);
    solid(WeatheredMetal,at(x,1.49f,z),{2.75f,2.04f,1.91f},zinc);
    for (int i=0;i<10;++i) {
        const float h=.59f+.2f*float(i);
        const auto c=colored(i%2?oxide:brand,.55f+.4f*random01(yard.seed+unsigned(i)));
        a.cube(WeatheredMetal,at(x,h,z),{2.78f+.45f*random01(unsigned(i)),.17f,2.06f},c,
            .17f*std::sin(float(i)));
    }
}

template<class A,class Light>
void floodPosts(A& a,const Site& yard,Light flood) {
    for (float d:{-1.f,1.f}) for (float x:{19.f,50.7f}) {
        const auto post=yard.at(x,0,d*51.75f);
        a.cyl(BridgeSteel,post+up*5.f,{.29f,10.f,.29f},zinc);
        a.obstacle(post+up*5.f,{.32f,10,.32f});
        a.cube(BridgeSteel,post+up*10.f,{2.68f,.41f,.89f},tar);
        a.cube(NeutralDiffuser,post+up*9.76f,{2.48f,.09f,.78f},cream);
        flood(post+up*9.64f-along*(d*.18f),{0,-.8f,-d},27900.f,38.f);
    }
}

inline void build(Art& a) {
    a.flush();
    buildInventory(a);
    for (const auto& yard:salvage_sites::yards) {
        fence(a,yard);
        entrance(a,yard);
        receiving(a,yard);
        // Link the gate and yard floods to the street-light day/night cycle.
        const auto flood=[&](V3 p,V3 dir,float power,float reach) {
            auto light=stripLight(p,rf::normalized(dir),along*1.1f,.19f,power,reach,.73f,1.34f,cream);
            light.castShadow=false;
            light.shadowId=(1ull<<44)+a.art.lights.size();
            a.roadsideLight(light,~0u,true);
        };
        flood(yard.at(0,4.27f,0),{-1,-1,0},9100.f,20.f);
        floodPosts(a,yard,flood);
        a.flush();
    }
}
} // namespace relay::scenery::salvage
