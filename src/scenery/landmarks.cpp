#include "landmarks.hpp"
#include "facilities.hpp"
#include "sign_atlas.hpp"
#include "architecture.hpp"
#include "storefronts.hpp"
#include "props.hpp"
#include "vegetation.hpp"

#include <cstdio>

namespace relay::scenery {

void clockHouse(Art& a,float width,float depth,bool details) {
    constexpr Color stone{.83f,.78f,.69f,1}, copper{.33f,.56f,.51f,1};
    const float front=depth*.5f;
    if (!details) {
        a.rounded(FoundryStone,{0,4.9f,0},{width,10.f,depth},stone);
        a.cube(Brick,{0,10.25f,0},{width+.35f,.76f,depth+.35f},{.84f,.62f,.51f,1});
        a.cube(FoundryStone,{0,15.3f,0},{5.4f,10.5f,5.4f},stone);
        a.cube(Roof,{0,20.75f,0},{6.12f,.65f,6.12f},copper);
        a.bucket[Roof].add(gfx::makeCylinder(8),rf::compose({0,21.45f,0},{},{4.9f,1.45f,4.9f}),copper);
        a.beam(WeatheredMetal,{0,22.1f,0},{0,24.65f,0},.11f,.11f,copper);
        a.obstacle({0,4.88f,0},{width,10.f,depth});
        return;
    }
    const auto disc=gfx::makeCylinder(44);
    for (unsigned i=0;i<4;++i) {
        const float yaw=float(i)*rf::pi*.5f;
        const auto turn=[&](V3 p) { return rf::rotate(p,yaw); };
        const auto clock=[&](Finish finish,float z,float diameter,float thick,Color color) {
            const auto center=turn({0,17.25f,z});
            const auto bank=rf::compose({}, {std::sin(rf::pi*.25f),0,0,std::cos(rf::pi*.25f)},
                {diameter,thick,diameter});
            a.bucket[finish].add(disc,objectBasis(center,yaw)*bank,color);
        };
        clock(WeatheredMetal,2.78f,3.98f,.14f,copper);
        clock(AmberLamp,2.872f,3.66f,.037f,{.60f,.57f,.43f,1});
        const auto hand=[&](float angle,float from,float to,float width) {
            const auto at=[&](float r){return turn({r*std::sin(angle),17.25f+r*std::cos(angle),2.908f});};
            a.beam(Charcoal,at(from),at(to),width,.045f,{.45f,.42f,.37f,1});
        };
        for (int t=0;t<12;++t) hand(float(t)*rf::pi/6.f,1.4f,1.63f,.064f);
        hand(2.3f,-.19f,1.19f,.094f);
        hand(-.79f,-.12f,.82f,.155f);
    }
    for (int i=-2;i<=2;++i) {
        const float x=float(i)*width*.185f;
        a.rounded(FoundryStone,{x,4.25f,front+.13f},{.51f,8.12f,.37f},stone);
        if (i==2) continue;
        a.cube(Charcoal,{x+width*.092f,3.93f,front+.045f},{1.52f,4.52f,.13f});
        a.cube(WarmWindow,{x+width*.092f,3.93f,front+.124f},{1.33f,4.17f,.024f},{.53f,.43f,.35f,1});
        a.cube(WeatheredMetal,{x+width*.092f,3.88f,front+.151f},{.086f,4.23f,.059f});
    }
    a.cube(Charcoal,{0,7.96f,front+.12f},{width*.82f,1.14f,.23f},{.65f,.66f,.61f,1});
    lettering(a,AmberLamp,"FOUNDRY PUMP HOUSE",{0,7.96f,front+.245f},{1,0,0},{0,1,0},.101f,{.65f,.59f,.46f,1});
    for (float side:{-1.f,1.f}) {
        const float x=side*(width*.5f-.89f);
        a.pipe(WeatheredMetal,std::array{V3{x,.46f,front+.51f},V3{x,8.13f,front+.51f},
            V3{x-side*.18f,8.51f,front+.44f},V3{x-side*.63f,8.52f,front+.21f},
            V3{x-side*1.28f,8.52f,front+.16f}},.151f,copper);
        for (int i=0;i<6;++i)
            a.cyl(Steel,{x,.77f+float(i)*1.38f,front+.51f},{.387f,.087f,.387f},copper);
        a.cyl(WeatheredMetal,{x-side*.71f,10.74f,front-1.46f},{.68f,1.46f,.68f},copper);
        a.cyl(Charcoal,{x-side*.71f,11.49f,front-1.46f},{.75f,.11f,.75f},stone);
        ventSteam(a,{x-side*.71f,11.55f,front-1.46f},2.55f);
    }
}

void foundryStore(Art& a,float width,float depth,unsigned shop,bool details) {
    constexpr std::array<Color,3> trim{{{.24f,.47f,.34f,1},{.29f,.45f,.57f,1},{.54f,.28f,.42f,1}}};
    const float front=depth*.5f,height=shop==1?5.4f:8.7f;
    if (!details) {
        a.rounded(shop==1?Brick:FoundryStone,{0,height*.5f-.06f,0},{width,height,depth},{.94f,.92f,.86f,1});
        a.cube(Roof,{0,height,0},{width+.63f,.44f,depth+.52f},trim[shop]);
        if (shop!=1) {
            for (float x:{-.24f,.24f})
                a.cube(Glass,{x*width,height-2.44f,front+.06f},{width*.29f,1.83f,.13f},trim[shop]);
        }
        a.obstacle({0,height*.5f-.06f,0},{width,height,depth});
        return;
    }
    const float awning=shop==1?1.0f:1.42f;
    const Color tone=trim[shop];
    a.cube(Charcoal,{0,1.56f,front+.10f},{width*.90f,3.11f,.23f},tone);
    const float window=width*.19f;
    for (int i=-2;i<=2;++i) {
        const float x=float(i)*window;
        const Finish glazing=shop==1 && i<0?Steel:shop==2?CoolWindow:WarmWindow;
        a.cube(glazing,{x,1.49f,front+.246f},{window*.86f,2.64f,.058f},
            shop==1 && i<0?Color{.49f,.55f,.60f,1}:Color{.71f,.65f,.58f,1});
        a.cube(WeatheredMetal,{x,1.06f,front+.284f},{window*.87f,.061f,.065f},tone);
        if (shop==1 && i<0) for (int y=0;y<7;++y)
            a.cube(Charcoal,{x,.48f+float(y)*.30f,front+.286f},{window*.85f,.041f,.052f});
    }
    const float nameplate=3.60f;
    const float ledWidth=std::min(width*.86f,7.4f),ledHeight=ledWidth*float(shopAtlas.height)/float(shopAtlas.width);
    a.cube(WeatheredMetal,{0,nameplate,front+.19f},{ledWidth+.24f,ledHeight+.184f,.39f},tone);
    ledCabinet(a,shopAtlas,20u+shop,CitySignType::Storefront,{0,nameplate,front+.421f},{0,0,1},
        ledWidth,ledHeight,.132f);
    for (int i=0;i<11;++i) {
        const float band=width*.083f,x=(float(i)-5.f)*band;
        a.beam(WeatheredMetal,{x,3.22f,front+.23f},{x,2.74f,front+awning},band,.064f,
            shop==0 && i%2==0?Color{.77f,.73f,.56f,1}:tone);
    }
    if (shop==1) {
        const V3 utility{width*.36f,height+.22f,front-.82f};
        serviceModule(a,utility,tone);
        ventSteam(a,utility+V3{-.48f,2.57f,.07f},1.56f);
    }
}

void marketFanlight(Art& a,float x,float y,float z,float radius) {
    constexpr Color stone{.90f,.82f,.68f,1},mortar{.73f,.71f,.66f,1};
    const auto arch=[&](float angle,float spread,float rise,float depth) {
        return V3{x+std::cos(angle)*spread,y+std::sin(angle)*rise,z+depth};
    };
    constexpr unsigned blocks=11;
    for (unsigned i=0;i<blocks;++i) {
        const float left=rf::pi*float(i)/blocks,right=rf::pi*float(i+1u)/blocks;
        const auto low=[&](float angle,float depth) { return arch(angle,radius,.47f,depth); };
        a.bucket[WarmWindow].triangle({x,y,z+.054f},low(left,.054f),low(right,.054f),
            {.67f,.63f,.55f,1},{0,0,1});
        const auto p=low(left+.010f,.221f),q=low(right-.010f,.221f);
        const float cap=i==blocks/2?.234f:.190f;
        const auto r=arch(right-.010f,radius+.185f,.47f+cap,.221f);
        const auto s=arch(left+.010f,radius+.185f,.47f+cap,.221f);
        a.bucket[FoundryStone].quad(p,s,r,q,colored(stone,.91f+.047f*float(i%3)),{0,0,1});
        a.bucket[FoundryStone].quad(p,q,q-V3{0,0,.19f},p-V3{0,0,.19f},mortar,{0,-1,0});
        a.bucket[FoundryStone].quad(s,s-V3{0,0,.207f},r-V3{0,0,.207f},r,mortar,{0,1,0});
    }
    a.beam(BridgeSteel,{x-radius,y,z+.096f},{x+radius,y,z+.096f},.067f,.093f);
    for (float angle:{.71f,1.57f,2.43f})
        a.beam(BridgeSteel,{x+std::cos(angle)*radius*.28f,y,z+.077f},arch(angle,radius,.456f,.077f),.023f,.027f);
}

void marketArcade(Art& a,float width,float facade) {
    constexpr unsigned sections=6,bays=9;
    const float span=width*.876f,back=facade-.09f,reach=2.34f;
    constexpr Color green{.76f,.88f,.78f,1},patina{.76f,.66f,.51f,1},glass{.77f,.88f,.83f,1};
    const auto at=[&](float x,float t) {
        return V3{x,4.94f-.55f*t+.105f*std::sin(t*rf::pi),back+reach*t};
    };
    const auto pane=[&](float x,float t) {
        const float slope=-.55f+.105f*rf::pi*std::cos(t*rf::pi);
        return gfx::Vertex{at(x,t),rf::normalized({0,reach,-slope}),glass,x/span+.5f,t};
    };
    const float half=span*.5f;
    for (unsigned i=0;i<sections;++i) {
        const float start=float(i)/sections,end=float(i+1u)/sections;
        a.bucket[DisplayGlass].smoothQuad(pane(-half,start),pane(half,start),pane(half,end),pane(-half,end));
        a.beam(BridgeSteel,at(-half,end),at(half,end),.056f,.063f,green);
        for (unsigned j=0;j<=bays;++j) {
            const float x=rf::mix(-half,half,float(j)/bays);
            a.beam(BridgeSteel,at(x,start),at(x,end),.066f,.065f,green);
        }
    }
    a.cube(WeatheredMetal,{0,4.865f,back+.11f},{span+.22f,.204f,.246f},green);
    a.beam(BridgeSteel,at(-half,1.f)+V3{0,-.055f,0},at(half,1.f)+V3{0,-.055f,0},.186f,.18f,green);
    a.beam(TowerBand,at(-half,1.f)+V3{0,.015f,.087f},at(half,1.f)+V3{0,.015f,.087f},.035f,.031f,patina);
    for (float mix:{-.419f,-.249f,0.f,.249f,.419f}) {
        const auto hook=at(span*mix,.91f)+V3{0,-.091f,0};
        const V3 mount{span*mix,3.60f,facade-.074f};
        a.rounded(FoundryStone,mount+V3{0,-.041f,.085f},{.31f,.52f,.194f},patina);
        a.beam(BridgeSteel,mount,hook,.082f,.104f,green);
        a.beam(Steel,mount+V3{0,.379f,0},hook,.039f,.046f,green);
    }
    a.pipe(WeatheredMetal,std::array{at(-half,.986f)-V3{0,.109f,0},at(-half,.20f)-V3{0,.116f,0},
        V3{-half,4.31f,facade+.123f},V3{-half,.59f,facade+.123f}},.061f,patina);
}

void districtLandmark(Art& a,float width,float depth,District district,bool details) {
    const bool market=district==District::Westbank,east=district==District::Eastbank;
    const float height=market?8.5f:east?6.8f:5.7f,facade=depth*.5f+.12f;
    const auto wall=market?Brick:east?Stucco:Timber;
    const Color palette=market?Color{.88f,.71f,.56f,1}:east?Color{.59f,.76f,.74f,1}:Color{.83f,.72f,.52f,1};
    if (!details) {
        a.cube(wall,{0,height*.5f,0},{width,height,depth},palette);
        a.obstacle({0,height*.5f,0},{width,height,depth});
        a.cube(FoundryStone,{0,.21f,0},{width+.33f,.42f,depth+.31f},{.78f,.71f,.61f,1});
        if (east) {
            a.rounded(CorrugatedMetal,{0,height+.11f,.37f},{width+1.17f,.34f,depth+.89f},{.35f,.57f,.58f,1});
            a.rounded(CorrugatedMetal,{0,height+.45f,.12f},{width*.78f,.43f,depth*.73f},{.47f,.67f,.64f,1});
        } else {
            const float half=width*.52f;
            const V3 ridge{0,height+width*.17f,0};
            for (float side:{-1.f,1.f}) {
                const V3 corner{side*half,height,0},tip{0,0,depth*.52f};
                a.bucket[RoofTile].quad(corner-tip,corner+tip,ridge+tip,ridge-tip,palette,{0,1,0});
                a.bucket[wall].triangle({-half,height,side*tip.z},{half,height,side*tip.z},ridge+tip*side,
                    palette,{0,0,side});
            }
            a.beam(WeatheredMetal,ridge+V3{0,0,-depth*.53f},ridge+V3{0,0,depth*.53f},.24f,.19f,palette);
        }
        return;
    }
    const float bay=width*.163f;
    for (int i=-2;i<=2;++i) {
        const float x=float(i)*bay*1.10f,y=market?2.38f:2.11f,w=bay*.40f;
        const auto frame=market?FoundryStone:east?Steel:Timber;
        a.cube(Charcoal,{x,y,facade},{2.f*w+.31f,3.15f,.12f},{.63f,.61f,.56f,1});
        a.cube(i%2?(east?CoolWindow:WarmWindow):Glass,{x,y,facade+.081f},{w*2.f,2.96f,.070f},
               {.68f,.71f,.71f,1});
        for (float side:{-1.f,0.f,1.f})
            a.cube(frame,{x+w*side,y,facade+.139f},{side==0?.046f:.133f,3.12f,.113f},palette);
        a.cube(frame,{x,y-1.51f,facade+.19f},{2.f*w+.32f,.15f,.27f},palette);
        a.cube(frame,{x,y+.94f,facade+.144f},{2.f*w+.055f,.070f,.082f},palette);
        if (market) marketFanlight(a,x,y+1.48f,facade,w);
    }
    if (market) {
        marketArcade(a,width,facade);
    } else if (east) {
        // Enamel bands follow the rounded edge of the ferry hall's entrance hood.
        const float span=width*.89f;
        constexpr Color blue{.43f,.79f,.90f,1},enamel{.69f,.90f,.87f,1};
        a.rounded(BridgeSteel,{0,4.027f,facade+.582f},{span,.33f,1.47f},blue);
        for (float y:{3.944f,4.11f})
            a.rounded(TowerBand,{0,y,facade+1.286f},{span-.37f,.053f,.128f},enamel);
        for (float x:{-.34f,-.17f,.17f,.34f})
            a.beam(Steel,{x*span,3.56f,facade-.039f},{x*span,3.88f,facade+1.121f},.079f,.092f,blue);
        const float x=bay*1.1f;
        a.rounded(BridgeSteel,{x,2.434f,facade+.18f},{bay*.75f,.38f,.088f},blue);
        lettering(a,White,"TICKETS",{x,2.445f,facade+.235f},{1,0,0},{0,1,0},.038f,enamel);
        a.rounded(TowerBand,{x,1.17f,facade+.261f},{bay*.74f,.076f,.337f},enamel);
        a.cube(Charcoal,{x,1.496f,facade+.16f},{bay*.58f,.56f,.089f},{.80f,.86f,.88f,1});
        a.cube(DisplayGlass,{x,1.496f,facade+.213f},{bay*.54f,.50f,.018f});
        for (int vent=-2;vent<=2;++vent)
            a.cube(Steel,{x+float(vent)*.031f,1.473f,facade+.230f},{.012f,.097f,.017f},enamel);
    } else {
        const float z=depth*.52f+.051f,ridge=height+width*.17f,feet=width*.486f;
        constexpr Color oak{.77f,.62f,.41f,1};
        const V3 crown{0,ridge-.124f,z};
        a.beam(Timber,{-feet,height+.105f,z},{feet,height+.105f,z},.181f,.193f,oak);
        a.beam(Timber,{0,height+.13f,z},crown,.20f,.166f,oak);
        for (float side:{-1.f,1.f}) {
            a.beam(Timber,{side*feet,height+.112f,z},crown,.177f,.192f,oak);
            a.beam(Timber,{0,height+.241f,z},{side*feet*.53f,rf::mix(height,ridge,.473f),z},.122f,.138f,oak);
            a.rounded(WeatheredMetal,{side*feet*.54f,height+.105f,z+.108f},{.122f,.142f,.056f},{.64f,.66f,.61f,1});
        }
    }
    // Central public doors under the market arcade, ferry canopy and press.
    const float doorWidth=std::min(bay*.385f,1.21f);
    const auto metal=east?AnodizedTrim:WeatheredMetal;
    a.cube(metal,{0,1.49f,facade+.267f},{2.f*doorWidth+.11f,2.96f,.158f},palette);
    for (float side:{-1.f,1.f}) {
        const float x=doorWidth*.5f*side;
        a.cube(DisplayGlass,{x,1.60f,facade+.359f},{doorWidth-.088f,2.54f,.061f},palette);
        a.cube(metal,{x,.24f,facade+.36f},{doorWidth-.076f,.26f,.081f},palette);
        a.cube(White,{x,1.43f,facade+.403f},{doorWidth-.084f,.064f,.028f},palette);
        a.cube(Galvanized,{side*.165f,1.23f,facade+.468f},{.055f,.75f,.059f},palette);
        for (float y:{.93f,1.53f})
            a.cube(metal,{side*.165f,y,facade+.419f},{.052f,.071f,.117f},palette);
    }
    const float signY=height*.786f;
    if (market || east) {
        const float w=std::min(width*.62f,8.75f),h=w*float(shopAtlas.height)/float(shopAtlas.width);
        a.rounded(market?Timber:WeatheredMetal,{0,signY,facade+.21f},{w+.29f,h+.189f,.302f},palette);
        ledCabinet(a,shopAtlas,market?23u:13u,CitySignType::Storefront,{0,signY,facade+.42f},
            {0,0,1},w,h,.128f);
    } else {
        a.rounded(Timber,{0,signY,facade+.21f},{width*.67f,.79f,.27f},palette);
        a.cube(Charcoal,{0,signY,facade+.365f},{width*.63f,.65f,.052f},{.62f,.63f,.58f,1});
        lettering(a,AmberLamp,"ORCHARD PRESS",{0,signY,facade+.420f},{1,0,0},{0,1,0},.060f);
    }
    for (float side:{-1.f,1.f}) {
        const V3 at{side*width*.31f,east?3.768f:signY-.72f,facade+(east?.86f:.35f)};
        a.rounded(WeatheredMetal,at,{.27f,.17f,.46f},palette);
        a.cube(east?Glow:AmberLamp,at-V3{0,.095f,0},{.198f,.035f,.346f});
        a.art.lights.push_back(stripLight(at+V3{0,-.141f,.082f},{0,-.87f,.49f},{0,0,.153f},.084f,
            755.f,12.f,.40f,.91f,gfx::lightColorTemperature(east?4200.f:2830.f)));
    }
}

void civicSquare(Art& a,const CityLayout& city) {
    V3 center{162.f,0.f,351.f};
    const bool fountain=city.landUse(center)==LandUse::Civic && city.roadClearance(center)>=12.f &&
        !city.highway().reserves(center,9.3f);
    for (int x=0;x<30;++x) {
        for (int z=0;z<31;++z) {
            V3 treePosition{34.f+float(x)*9.2f,0.f,150.f+float(z)*11.7f};
            if (city.landUse(treePosition)!=LandUse::Civic || city.roadClearance(treePosition)<11.f ||
                (fountain && rf::flatDistance(treePosition,center)<11.f)) continue;
            if ((x*7+z*3)%23==0) {
                treePosition.y=city.elevation(treePosition.x,treePosition.z)-.1f;
                tree(a,treePosition,5.f+2.f*random01(unsigned(x*1787+z*97)),.53f);
            }
            a.flush();
        }
    }

    if (!fountain) return;
    center.y=city.elevation(center.x,center.z);
    a.rounded(FoundryStone,center+V3{0,.18f,0},{10.2f,.34f,10.2f},{.79f,.76f,.67f,1});
    a.cyl(FoundryStone,center+V3{0,.52f,0},{7.2f,.35f,7.2f},{.71f,.73f,.70f,1});
    a.cyl(HarborWater,center+V3{0,.714f,0},{6.9f,.019f,6.9f},{.73f,.92f,.98f,1});
    a.cyl(RusticatedStone,center+V3{0,1.04f,0},{1.92f,1.31f,1.92f},{.68f,.70f,.65f,1});
    // Two tilted cut-metal rings share the central pedestal.
    for (unsigned ring=0;ring<2u;++ring) {
        const float turn=.65f+float(ring)*1.48f;
        const V3 across{std::cos(turn),0.f,std::sin(turn)};
        const V3 rise{-.31f*std::sin(turn),.951f,.31f*std::cos(turn)};
        std::array<V3,29> curve;
        const float radius=ring?2.16f:2.61f;
        const auto middle=center+V3{0,3.54f+float(ring)*.68f,0}+across*(ring?.37f:-.23f);
        for (std::size_t n=0;n<curve.size();++n) {
            const float angle=rf::pi*2.f*float(n)/float(curve.size()-1u);
            curve[n]=middle+(across*std::cos(angle)+rise*std::sin(angle))*radius;
        }
        a.pipe(ring?AnodizedTrim:CopperPanel,curve,ring?.092f:.148f,{.92f,.87f,.81f,1});
        a.beam(MarineSteel,center+V3{0,1.52f,0},curve[21],.158f,.177f,{.87f,.86f,.77f,1});
    }
    for (unsigned n=0;n<4u;++n) {
        const float yaw=float(n)*rf::pi*.5f+.21f;
        const V3 out{std::sin(yaw),0,std::cos(yaw)},right{out.z,0,-out.x};
        const auto mount=center+out*2.83f+V3{0,.758f,0};
        const Color hue=n%2u?Color{.26f,.71f,.99f,1}:Color{.99f,.53f,.31f,1};
        a.rounded(Charcoal,mount,{.53f,.16f,.34f},{.80f,.76f,.69f,1},yaw);
        a.cube(Glow,mount+V3{0,.086f,0},{.43f,.032f,.25f},colored(hue,.71f),yaw);
        auto wash=stripLight(mount+V3{0,.118f,0},V3{0,.87f,0}-out*.49f,right*.17f,.083f,
            380.f,10.4f,.42f,.83f,hue);
        wash.stableDirectLighting=true;
        wash.contactShadowReach=0.f;
        a.art.lights.push_back(wash);
    }
    a.obstacle(center+V3{0,.48f,0},{7.1f,.96f,7.1f});
    a.flush();
    for (int i=0;i<8;++i) {
        const float yaw=rf::pi*float(i)*.25f;
        auto bench=center+rf::rotate({0,0,7.62f},yaw);
        bench.y=city.elevation(bench.x,bench.z)+.026f;
        roadsideBench(a,bench,yaw,{.76f,.63f,.49f,1});
    }
    a.flush();
}

} // namespace relay::scenery
