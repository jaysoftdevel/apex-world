#include "workshop_interiors.hpp"
#include "facilities.hpp"
#include "props.hpp"

namespace relay::scenery {
namespace {

constexpr Color grey{.38f,.44f,.46f,1}, steelTint{.63f,.68f,.70f,1}, pale{.85f,.88f,.85f,1},
    caution{.87f,.67f,.23f,1}, blackRubber{.21f,.23f,.25f,1};

void workbench(Art& a,V3 p,Color accent,bool diagnostics) {
    a.rounded(PressedSteel,p+V3{0,.50f,0},{2.54f,.98f,.77f},accent);
    a.rounded(WeatheredMetal,p+V3{0,1.015f,0},{2.67f,.107f,.87f},steelTint);
    for (float x:{-.79f,0.f,.79f}) for (unsigned drawer=0;drawer<4u;++drawer) {
        const V3 front=p+V3{x,.22f+float(drawer)*.202f,.397f};
        a.cube(PressedSteel,front,{.744f,.171f,.035f},accent);
        a.rounded(Steel,front+V3{0,.04f,.035f},{.48f,.026f,.055f},steelTint);
    }
    a.rounded(WeatheredMetal,p+V3{0,1.58f,-.35f},{2.60f,1.01f,.079f},grey);
    a.cube(NeutralDiffuser,p+V3{0,2.074f,-.19f},{2.39f,.033f,.10f},pale);
    const V3 vise=p+V3{1.01f,1.164f,.12f};
    a.rounded(PressedSteel,vise,{.29f,.22f,.33f},accent);
    a.cube(Steel,vise+V3{0,.125f,.11f},{.294f,.155f,.070f},steelTint);
    a.cube(Steel,vise+V3{0,.125f,-.12f},{.294f,.155f,.070f},steelTint);
    a.beam(Steel,vise+V3{-.21f,-.012f,.211f},vise+V3{.21f,-.012f,.211f},.023f,.024f,steelTint);
    for (unsigned i=0;i<7u;++i) {
        const V3 hook=p+V3{-1.14f+float(i)*.27f,1.885f-float(i%3u)*.145f,-.291f};
        a.beam(Steel,hook,hook+V3{.024f,-.30f-float(i)*.018f,.006f},.038f,.032f,steelTint);
        a.cyl(Steel,hook+V3{.023f,-.30f-float(i)*.018f,.009f},{.080f,.080f,.065f},steelTint);
    }
    if (!diagnostics) return;
    a.cube(Charcoal,p+V3{.66f,1.38f,-.21f},{.68f,.48f,.13f},grey);
    a.cube(CoolWindow,p+V3{.66f,1.38f,-.132f},{.61f,.41f,.011f},{.27f,.58f,.78f,1});
    for (unsigned i=0;i<5u;++i) {
        const V3 start=p+V3{.436f,1.49f-float(i)*.067f,-.125f};
        a.cube(NeutralDiffuser,start+V3{.105f,0,0},{.21f,.013f,.008f},{.52f,.83f,.73f,1});
    }
}

void wheelRack(Art& a,V3 p,Color accent) {
    constexpr Quat upright{.7071068f,0,0,.7071068f};
    for (float x:{-1.25f,1.25f}) for (float z:{-.39f,.39f})
        a.cube(Steel,p+V3{x,1.06f,z},{.09f,2.12f,.09f},accent);
    for (float level:{.45f,1.15f,1.85f}) {
        a.cube(WeatheredMetal,p+V3{0,level-.280f,0},{2.58f,.066f,.88f},steelTint);
        for (int i=0;i<4;++i) {
            const V3 wheel=p+V3{-.87f+float(i)*.58f,level,0};
            a.bucket[Rubber].add(a.cylinder,rf::compose(wheel,upright,{.56f,.29f,.56f}),blackRubber);
            a.bucket[Steel].add(a.cylinder,rf::compose(wheel+V3{0,0,.152f},upright,{.37f,.018f,.37f}),steelTint);
            a.bucket[Charcoal].add(a.cylinder,rf::compose(wheel+V3{0,0,.164f},upright,{.19f,.016f,.19f}),grey);
        }
    }
}

void hydraulicLift(Art& a,V3 p,Color accent) {
    for (const float side:{-1.f,1.f}) {
        const V3 column=p+V3{side*1.72f,0,0};
        a.rounded(Steel,column+V3{0,.075f,0},{.53f,.15f,.52f},steelTint);
        a.rounded(PressedSteel,column+V3{0,1.68f,0},{.26f,3.28f,.32f},accent);
        a.cube(Charcoal,column+V3{0,1.67f,.169f},{.164f,2.59f,.034f},grey);
        a.cube(PressedSteel,column+V3{0,.83f,.209f},{.215f,.48f,.121f},steelTint);
        for (float end:{-1.f,1.f}) {
            const V3 arm=column+V3{0,.26f,end*.18f};
            const V3 knee=arm+V3{-.79f*side,0,end*.43f};
            const V3 foot=knee+V3{-.39f*side,0,end*.43f};
            a.beam(Accent,arm,knee,.136f,.089f,caution);
            a.beam(Steel,knee,foot,.115f,.080f,steelTint);
            a.cyl(Rubber,foot+V3{0,.049f,0},{.166f,.068f,.166f},blackRubber);
        }
    }
    a.cube(PressedSteel,p+V3{0,3.23f,0},{3.62f,.183f,.20f},accent);
    a.cube(NeutralDiffuser,p+V3{0,3.125f,0},{3.01f,.041f,.10f},pale);
}

void partsShelves(Art& a,V3 p,Color accent,unsigned tiers) {
    for (float side:{-1.f,1.f}) for (float z:{-.31f,.31f})
        a.cube(PressedSteel,p+V3{side*1.42f,1.13f,z},{.097f,2.26f,.10f},accent);
    for (unsigned shelf=0;shelf<tiers;++shelf) {
        const float y=.17f+float(shelf)*.64f;
        a.cube(WeatheredMetal,p+V3{0,y,0},{2.87f,.082f,.72f},steelTint);
        for (unsigned part=0;part<4u;++part) {
            const float edge=-1.05f+float(part)*.69f;
            const float size=.36f+.09f*float((part+shelf)%3u);
            stockCrate(a,p+V3{edge,y+.043f,0},.072f*(float(part)-1.5f),size,Timber);
        }
    }
}

void panelStand(Art& a,V3 p,Color accent,float height) {
    const V3 panel=p+V3{0,height,0};
    a.beam(Steel,p+V3{-1.05f,.14f,0},p+V3{-1.05f,height+.38f,0},.093f,.105f,steelTint);
    a.beam(Steel,p+V3{1.05f,.14f,0},p+V3{1.05f,height+.38f,0},.093f,.105f,steelTint);
    for (float x:{-1.05f,1.05f}) {
        a.beam(Steel,p+V3{x,.092f,-.46f},p+V3{x,.092f,.46f},.121f,.112f,steelTint);
        a.cyl(Rubber,p+V3{x,.063f,-.435f},{.14f,.126f,.14f},blackRubber);
        a.cyl(Rubber,p+V3{x,.063f,.435f},{.14f,.126f,.14f},blackRubber);
    }
    a.rounded(WeatheredMetal,panel,{1.86f,.29f,.35f},accent);
    for (float side:{-1.f,1.f}) {
        const V3 end=panel+V3{side*.92f,-.14f,-.061f};
        a.rounded(WeatheredMetal,end,{.45f,.40f,.35f},accent,side*.37f);
    }
    a.rounded(Charcoal,panel+V3{0,-.013f,.190f},{1.31f,.135f,.032f},grey);
}

void operatorCell(Art& a,V3 p,Color accent) {
    constexpr float width=4.10f;
    a.cube(InteriorAcoustic,p+V3{0,1.52f,-.76f},{width,3.06f,.15f},grey);
    a.cube(PressedSteel,p+V3{0,.49f,.69f},{width,.98f,.13f},grey);
    a.cube(PressedSteel,p+V3{0,2.78f,.69f},{width,.52f,.14f},grey);
    a.cube(DisplayGlass,p+V3{0,1.75f,.707f},{width-.23f,1.53f,.021f},{.71f,.82f,.86f,1});
    for (float x:{-1.97f,0.f,1.97f})
        a.cube(PressedSteel,p+V3{x,1.75f,.743f},{.074f,1.55f,.08f},accent);
    a.cube(NeutralDiffuser,p+V3{0,2.71f,.18f},{3.60f,.046f,.16f},pale);
    workbench(a,p+V3{.03f,0,-.12f},accent,true);
}

void wheelService(Art& a,Color accent) {
    wheelRack(a,{-.06f,0,-.32f},accent);
    // The tire changer has a turntable, swing arm, and floor pedals.
    a.rounded(PressedSteel,{1.14f,.38f,.428f},{.70f,.75f,.57f},accent);
    a.cyl(Steel,{1.14f,.785f,.41f},{.53f,.065f,.53f},steelTint);
    for (const float x:{-1.f,1.f}) for (const float z:{-1.f,1.f})
        a.cube(Charcoal,{1.14f+.145f*x,.833f,.36f+.145f*z},{.086f,.050f,.087f},grey);
    a.beam(WeatheredMetal,{1.41f,.76f,.04f},{1.41f,1.42f,.04f},.12f,.09f,accent);
    a.pipe(Steel,std::array{V3{1.41f,1.40f,.02f},V3{1.41f,1.38f,.34f},
        V3{1.17f,1.38f,.34f},V3{1.17f,1.17f,.34f}},.045f,steelTint);
    for (const float x:{1.02f,1.22f,1.42f})
        a.rounded(Charcoal,{x,.074f,.674f},{.125f,.062f,.092f},blackRubber);
}

void fabrication(Art& a,Color accent) {
    // A welding arm and perforated curtain divide the fabrication cell from the aisle.
    workbench(a,{-.36f,0,-.69f},accent,false);
    const Color curtain{.41f,.25f,.095f,1};
    a.beam(WeatheredMetal,{-1.69f,2.65f,-.89f},{-1.69f,2.65f,1.09f},.095f,.089f,grey);
    for (float z:{-1.07f,1.06f})
        a.cube(Steel,{-1.69f,1.34f,z},{.09f,2.68f,.09f},steelTint);
    for (unsigned i=0;i<11;++i) {
        const float z=-.99f+float(i)*.186f;
        a.cube(PressedSteel,{-1.69f,1.47f,z},{.057f,2.11f,.175f},colored(curtain,i%2u==0?.93f:1.04f));
    }
    a.rounded(Charcoal,{.63f,.50f,.53f},{.67f,.98f,.79f},grey);
    a.rounded(Accent,{.63f,.575f,.94f},{.51f,.46f,.09f},accent);
    a.cube(CoolWindow,{.60f,.70f,.994f},{.278f,.136f,.022f});
    a.pipe(WeatheredMetal,std::array{V3{.63f,.50f,.99f},V3{.59f,.24f,1.075f},V3{1.38f,.17f,1.077f},
        V3{1.52f,.42f,.70f},V3{1.37f,1.12f,.24f}},.021f,grey);
    a.beam(Steel,{1.47f,1.05f,-.49f},{1.47f,2.50f,-.49f},.096f,.102f,grey);
    a.pipe(Galvanized,std::array{V3{1.47f,2.50f,-.49f},V3{1.44f,2.52f,.07f},
        V3{1.28f,2.34f,.51f},V3{1.13f,2.21f,.54f}},.103f,steelTint);
    a.cyl(Galvanized,{1.13f,2.17f,.54f},{.34f,.17f,.34f},steelTint);
}

void mixingBench(Art& a,Color accent) {
    workbench(a,{},accent,false);
    for (unsigned i=0;i<8;++i) {
        const float t=float(i)/7.f;
        const float x=-1.05f+2.10f*t;
        const Color paint{rf::mix(accent.r,.85f,t),rf::mix(.23f,accent.g,t),.25f+.57f*(1.f-t),1};
        a.rounded(PressedSteel,{x,2.24f,-.344f},{.219f,.242f,.028f},paint);
        a.cyl(WeatheredMetal,{x,1.155f,-.12f},{.137f,.16f,.137f},paint);
        a.cyl(Steel,{x,1.24f,-.12f},{.144f,.021f,.144f},steelTint);
    }
    a.cube(PressedSteel,{0,2.47f,-.31f},{2.69f,.10f,.31f},grey);
    a.cube(NeutralDiffuser,{0,2.412f,-.227f},{2.49f,.026f,.10f},pale);
}

void partsLoft(Art& a,Color accent) {
    constexpr float height=2.58f, width=2.80f, rear=-2.72f, edge=.03f;
    const float depth=edge-rear, z=(rear+edge)*.5f;
    a.cube(PressedSteel,{0,height-.10f,z},{width,.20f,depth},grey);
    a.cube(Accent,{0,height-.12f,edge-.025f},{width,.19f,.065f},accent);
    for (const float x:{-1.29f,1.29f}) for (const float end:{-2.60f,-.16f})
        a.cube(Steel,{x,height*.49f,end},{.17f,height*.98f,.17f},accent);
    partsShelves(a,{0,0,-2.16f},accent,3u);
    for (unsigned i=0;i<5;++i)
        stockCrate(a,{-1.04f+.51f*float(i),height+.01f,-1.84f},.025f*float(i),.48f,Timber);
    constexpr float left=-1.33f,right=1.33f;
    for (const float y:{3.03f,3.54f}) {
        a.beam(Steel,{left,y,rear+.08f},{left,y,edge-.08f},.051f,.048f,steelTint);
        a.beam(Steel,{left,y,edge-.08f},{.11f,y,edge-.08f},.051f,.048f,steelTint);
        a.beam(Steel,{right,y,rear+.08f},{right,y,edge-.08f},.051f,.048f,steelTint);
    }
    for (const float x:{left,.11f,right})
        a.beam(Steel,{x,height,edge-.08f},{x,3.56f,edge-.08f},.041f,.041f,steelTint);
    for (unsigned i=0;i<14;++i) {
        const float ratio=float(i+1u)/14.f;
        a.cube(Steel,{.69f,height*ratio-.055f,rf::mix(2.69f,.10f,ratio)},
            {1.03f,.113f,.229f},steelTint);
    }
    for (const float x:{.15f,1.22f}) {
        const V3 first{x,1.04f,2.72f},last{x,3.56f,.03f};
        a.beam(Steel,first,last,.046f,.050f,steelTint);
        a.beam(PressedSteel,first-V3{0,.93f,0},last-V3{0,.98f,0},.081f,.139f,accent);
        for (const float part:{0.f,.33f,.66f,1.f}) {
            const auto upper=rf::mix(first,last,part);
            a.beam(Steel,upper-V3{0,.91f,0},upper,.040f,.041f,steelTint);
        }
    }
    a.cube(NeutralDiffuser,{0,height-.226f,-1.73f},{1.62f,.038f,.151f},pale);
}

void toolCart(Art& a,Color accent) {
    for (const float x:{-.53f,.53f}) for (const float z:{-.36f,.36f})
        a.cyl(Rubber,{x,.093f,z},{.17f,.17f,.17f},blackRubber);
    a.rounded(PressedSteel,{0,.52f,0},{1.21f,.70f,.80f},accent);
    a.rounded(Steel,{0,.883f,0},{1.30f,.079f,.89f},steelTint);
    for (unsigned i=0;i<4;++i) {
        const float y=.282f+float(i)*.143f;
        a.cube(PressedSteel,{0,y,.404f},{1.088f,.122f,.026f},accent);
        a.cube(Steel,{0,y+.024f,.433f},{.70f,.022f,.041f},steelTint);
    }
    a.pipe(Steel,std::array{V3{.53f,.93f,-.35f},V3{.67f,1.01f,-.33f},V3{.67f,1.01f,.31f},
        V3{.53f,.93f,.34f}},.031f,steelTint);
    a.rounded(Charcoal,{-.17f,.954f,-.096f},{.65f,.067f,.364f},grey);
    for (unsigned i=0;i<5;++i) {
        const float x=-.38f+float(i)*.108f;
        a.beam(Steel,{x,1.f,-.212f},{x+.045f,1.012f,.026f},.036f,.021f,steelTint);
    }
    a.cyl(WeatheredMetal,{.33f,1.061f,-.043f},{.134f,.279f,.134f},caution);
}

void bayEquipment(Art& a,BayUse use,Color accent,bool driveIn) {
    using enum BayUse;
    switch (use) {
    case Dyno: workshopStation(a,WorkshopRoom::Performance,{},driveIn); return;
    case Alignment: workshopStation(a,WorkshopRoom::Body,{},driveIn); return;
    case Spray: workshopStation(a,WorkshopRoom::Paint,{},driveIn); return;
    case Lift:
        hydraulicLift(a,{},accent);
        if (driveIn) for (const float side:{-1.f,1.f})
            a.obstacle({side*1.72f,1.68f,0},{.53f,3.36f,.56f});
        return;
    case Tires: wheelService(a,accent); break;
    case Diagnostics: workbench(a,{},accent,true); break;
    case Bench: workbench(a,{},accent,false); break;
    case Compressor: serviceModule(a,{},accent); break;
    case Mixing: mixingBench(a,accent); break;
    case Panel: panelStand(a,{},accent,1.36f); break;
    case Fabrication: fabrication(a,accent); break;
    case Control: operatorCell(a,{},accent); break;
    case Parts: partsShelves(a,{},accent,3u); break;
    case Loft: partsLoft(a,accent); break;
    case ToolCart: toolCart(a,accent); break;
    }
    if (driveIn) {
        const auto size=baySize(use);
        a.obstacle({0,size.height*.5f,0},{size.width,size.height,size.depth});
    }
}

} // namespace

void installWorkshopBay(Art& a,const WorkshopBay& bay,Color accent,bool driveIn) {
    std::array<std::size_t,Count> begin{};
    for (unsigned i=0;i<Count;++i) begin[i]=a.bucket[i].vertices.size();
    const auto firstLight=a.art.lights.size(),firstObstacle=a.art.obstacles.size();
    bayEquipment(a,bay.use,accent,driveIn);
    for (unsigned i=0;i<Count;++i) for (auto& vertex:std::span(a.bucket[i].vertices).subspan(begin[i])) {
        vertex.p=bay.center+rf::rotate(vertex.p,bay.yaw);
        vertex.n=rf::rotate(vertex.n,bay.yaw);
    }
    for (auto& light:std::span(a.art.lights).subspan(firstLight)) {
        light.position=bay.center+rf::rotate(light.position,bay.yaw);
        light.direction=rf::rotate(light.direction,bay.yaw);
        light.sourceSpan=rf::rotate(light.sourceSpan,bay.yaw);
        light.sourceCrossSpan=rf::rotate(light.sourceCrossSpan,bay.yaw);
    }
    for (auto& obstacle:std::span(a.art.obstacles).subspan(firstObstacle)) {
        obstacle.position=bay.center+rf::rotate(obstacle.position,bay.yaw);
        obstacle.yaw+=bay.yaw;
    }
}

} // namespace relay::scenery
