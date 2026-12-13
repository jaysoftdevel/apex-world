#include "workshop_interiors.hpp"
#include "facilities.hpp"
#include "props.hpp"

namespace relay::scenery {
namespace {

using Equipment=WorkshopEquipment;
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

void mezzanine(Art& a,const WorkshopInterior& plan,bool parts) {
    const float z=plan.rear+1.39f, height=2.61f;
    const float span=std::min(plan.width*1.63f,11.3f);
    a.cube(PressedSteel,{0,height,z},{span,.195f,2.64f},grey);
    a.cube(Accent,{0,height,z+1.34f},{span,.131f,.065f},plan.accent);
    for (const float x:{-span*.469f,span*.469f})
        a.cube(PressedSteel,{x,height*.49f,z+1.23f},{.208f,height,.23f},plan.accent);
    for (unsigned post=0;post<=6u;++post) {
        const float x=span*(float(post)/6.f-.5f);
        a.beam(Steel,{x,height+.07f,z+1.24f},{x,height+1.15f,z+1.24f},.052f,.05f,steelTint);
    }
    a.beam(Steel,{-span*.5f,height+1.15f,z+1.24f},{span*.5f,height+1.15f,z+1.24f},.057f,.055f,steelTint);
    a.beam(Steel,{-span*.5f,height+.68f,z+1.24f},{span*.5f,height+.68f,z+1.24f},.045f,.048f,steelTint);
    if (parts) {
        for (int crate=-4;crate<=4;++crate)
            stockCrate(a,{float(crate)*.92f,height+.098f,z},float(crate)*.045f,.62f,Timber);
    } else {
        a.cube(InteriorPlaster,{0,height+1.001f,z-.040f},{span*.63f,1.84f,1.83f},pale);
        a.cube(CoolWindow,{0,height+1.01f,z+.89f},{span*.51f,1.03f,.025f},{.37f,.52f,.65f,1});
        for (float x:{-.21f,0.f,.21f})
            a.cube(PressedSteel,{x*span,height+1.01f,z+.93f},{.063f,1.09f,.056f},grey);
    }
    const float stair=span*.5f+.63f;
    for (unsigned step=0;step<14u;++step) {
        const float f=float(step+1u)/14.f;
        a.cube(Steel,{-stair,height*f,z+1.25f+3.28f*(1.f-f)},{1.02f,.11f,.27f},steelTint);
    }
    for (float rail:{-1.f,1.f}) {
        const float x=-stair+.49f*rail;
        const V3 ground{x,.97f,z+4.54f}, landing{x,height+1.01f,z+1.21f};
        a.beam(Steel,ground,landing,.053f,.052f,steelTint);
        for (float post:{0.f,.33f,.66f,1.f}) {
            const auto upper=rf::mix(ground,landing,post);
            a.beam(Steel,upper,upper-V3{0,.89f,0},.047f,.047f,steelTint);
        }
    }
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

} // namespace

void furnishWorkshop(Art& a,const WorkshopInterior& plan,WorkshopRoom role) {
    const auto equipment=plan.equipment;
    const auto accent=plan.accent;
    const float x=plan.width-2.23f;
    // Keep the working side of the main fixture readable beside the car
    // from the entry camera. Crates and secondary lifts stay at the back.
    const V3 right{x,0,std::max(plan.rear+2.83f,-3.15f)}, left{-x,0,plan.rear+2.53f};
    const V3 storage{-plan.width*.62f,0,plan.rear+.72f};
    if (role==WorkshopRoom::Paint) {
        workshopStation(a,WorkshopRoom::Paint,right,false);
        const V3 prep{left.x,0,left.z+.31f};
        workbench(a,prep,accent,equipment==Equipment::Fabrication);
        for (unsigned chip=0;chip<7u;++chip) {
            const V3 sample=prep+V3{-.98f+float(chip)*.322f,2.40f,-.285f};
            const float f=float(chip)/6.f;
            const Color tint{rf::mix(accent.r,.12f,f),rf::mix(accent.g,.72f,f),rf::mix(accent.b,.91f,f),1};
            a.rounded(PressedSteel,sample,{.242f,.348f,.071f},tint);
        }
        if (equipment==Equipment::PanelShop || equipment==Equipment::Fabrication)
            a.pipe(WeatheredMetal,std::array{right+V3{0,3.61f,-.90f},right+V3{0,4.03f,-.90f},
                right+V3{0,4.20f,-1.13f},right+V3{0,4.20f,-2.62f}},.207f,steelTint);
        return;
    }

    switch (equipment) {
    case Equipment::FastFit:
        wheelRack(a,storage,accent);
        hydraulicLift(a,right+V3{0,0,.97f},accent);
        workbench(a,left+V3{0,0,2.87f},accent,false);
        break;
    case Equipment::FarmBench:
        workbench(a,right,accent,false);
        partsShelves(a,storage,accent,2u);
        serviceModule(a,left+V3{0,0,2.13f},accent);
        break;
    case Equipment::Performance:
        workshopStation(a,WorkshopRoom::Performance,right,false);
        hydraulicLift(a,left+V3{0,0,.95f},accent);
        serviceModule(a,storage,accent);
        break;
    case Equipment::TuningLab:
        mezzanine(a,plan,false);
        workshopStation(a,WorkshopRoom::Performance,right+V3{0,0,1.36f},false);
        wheelRack(a,left+V3{0,0,1.36f},accent);
        break;
    case Equipment::EngineCell:
        operatorCell(a,{x,0,plan.rear+1.03f},accent);
        workshopStation(a,WorkshopRoom::Performance,right+V3{0,0,2.48f},false);
        workbench(a,storage,accent,true);
        break;
    case Equipment::PanelShop:
        workshopStation(a,WorkshopRoom::Body,right,false);
        panelStand(a,storage,accent,1.04f);
        panelStand(a,left+V3{0,0,2.02f},accent,1.44f);
        break;
    case Equipment::PanelPrep:
        panelStand(a,right,accent,1.26f);
        workbench(a,storage,accent,false);
        partsShelves(a,left+V3{0,0,2.07f},accent,2u);
        break;
    case Equipment::TimberCoachwork:
        panelStand(a,right,accent,1.35f);
        hydraulicLift(a,left+V3{0,0,1.25f},accent);
        workbench(a,storage,accent,false);
        break;
    case Equipment::Fabrication:
        operatorCell(a,{x,0,plan.rear+1.06f},accent);
        workshopStation(a,WorkshopRoom::Body,right+V3{0,0,2.11f},false);
        panelStand(a,left,accent,1.55f);
        break;
    case Equipment::FinishStation:
        workshopStation(a,WorkshopRoom::Paint,right,false);
        panelStand(a,storage,accent,1.05f);
        serviceModule(a,left+V3{0,0,2.81f},accent);
        break;
    case Equipment::FleetService:
        hydraulicLift(a,right+V3{0,0,1.05f},accent);
        hydraulicLift(a,left+V3{0,0,.64f},accent);
        workbench(a,storage,accent,true);
        break;
    case Equipment::QuickService:
        workbench(a,right,accent,false);
        wheelRack(a,storage,accent);
        panelStand(a,left+V3{0,0,1.62f},accent,1.f);
        break;
    case Equipment::MotorShed:
        serviceModule(a,right,accent);
        workbench(a,storage,accent,true);
        hydraulicLift(a,left+V3{0,0,2.05f},accent);
        break;
    case Equipment::PartsLoft:
        mezzanine(a,plan,true);
        partsShelves(a,right+V3{0,0,2.01f},accent,3u);
        workbench(a,left+V3{0,0,1.24f},accent,false);
        break;
    case Equipment::Electrical:
        workbench(a,right,accent,true);
        partsShelves(a,storage,accent,2u);
        workshopStation(a,WorkshopRoom::Repair,left+V3{0,0,.70f},false);
        break;
    }
}

} // namespace relay::scenery
