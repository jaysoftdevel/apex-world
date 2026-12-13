#include "workshop_interiors.hpp"
#include "facilities.hpp"
#include "materials.hpp"
#include "studio_lighting.hpp"

#include <frontier/platform.hpp>

namespace relay::scenery {
namespace {

using Structure=WorkshopStructure;
using Equipment=WorkshopEquipment;
constexpr Color warmWhite{.92f,.89f,.82f,1}, steelGrey{.53f,.59f,.61f,1},
    shadeGrey{.32f,.37f,.40f,1}, aislePaint{.88f,.72f,.22f,1};

constexpr std::array<WorkshopInterior,unsigned(WorkshopBranch::Count)> interiors{{
    {"INERTIA DYNO",Structure::Sawtooth,Equipment::Performance,RedBrick,"red-brick",
        {.66f,.45f,.34f,1},{.39f,.39f,.37f,1},{.86f,.52f,.26f,1},5.55f,.52f,4325.f,3,false},
    {"TIRES & BRAKES",Structure::LeanTo,Equipment::FastFit,PaintedCladding,"painted-clapboard",
        {.65f,.78f,.75f,1},{.49f,.50f,.47f,1},{.13f,.64f,.60f,1},4.52f,.46f,4890.f,2,false},
    {"RALLY SETUP",Structure::Mezzanine,Equipment::TuningLab,BoardConcrete,"board-concrete",
        {.74f,.79f,.81f,1},{.34f,.45f,.50f,1},{.21f,.54f,.85f,1},5.50f,.48f,5290.f,3,true},
    {"POWERTRAIN CALIBRATION",Structure::Gallery,Equipment::EngineCell,InteriorAcoustic,"acoustic-panels",
        {.49f,.58f,.61f,1},{.23f,.31f,.34f,1},{.48f,.80f,.76f,1},6.40f,.69f,5460.f,4,true},
    {"FARM WORKBENCH",Structure::TimberTruss,Equipment::FarmBench,BattenCladding,"board-and-batten",
        {.62f,.51f,.37f,1},{.46f,.40f,.33f,1},{.51f,.59f,.29f,1},4.35f,.48f,3970.f,2,false},
    {"PANEL AND PAINT",Structure::Clerestory,Equipment::PanelShop,CorrugatedMetal,"corrugated-zinc",
        {.60f,.70f,.75f,1},{.46f,.53f,.54f,1},{.22f,.64f,.75f,1},5.30f,.59f,5340.f,3,true},
    {"PREPARATION BAY",Structure::Vault,Equipment::PanelPrep,RusticatedStone,"rusticated-stone",
        {.69f,.70f,.67f,1},{.47f,.46f,.42f,1},{.51f,.56f,.68f,1},4.51f,.43f,4650.f,2,false},
    {"COACHWORK STUDIO",Structure::TimberTruss,Equipment::TimberCoachwork,Timber,"weathered-timber",
        {.76f,.58f,.39f,1},{.49f,.52f,.47f,1},{.52f,.70f,.42f,1},5.45f,.68f,5110.f,3,true},
    {"FABRICATION AND ALIGNMENT",Structure::Gantry,Equipment::Fabrication,SootBrick,"soot-brick",
        {.58f,.43f,.36f,1},{.37f,.38f,.37f,1},{.89f,.52f,.21f,1},6.32f,.51f,4520.f,4,true},
    {"FINISH PREPARATION",Structure::LeanTo,Equipment::FinishStation,CreamBrick,"cream-brick",
        {.87f,.78f,.62f,1},{.48f,.45f,.40f,1},{.75f,.30f,.22f,1},4.35f,.52f,5130.f,2,false},
    {"FLEET LIFT",Structure::Ribbed,Equipment::FleetService,PressedSteel,"pressed-steel",
        {.58f,.65f,.71f,1},{.43f,.44f,.42f,1},{.27f,.53f,.70f,1},5.30f,.46f,4670.f,3,false},
    {"GENERAL SERVICE",Structure::Vault,Equipment::QuickService,RedBrick,"red-brick",
        {.66f,.52f,.42f,1},{.45f,.42f,.38f,1},{.76f,.48f,.28f,1},4.45f,.47f,3850.f,2,false},
    {"MECHANICAL SERVICE",Structure::LeanTo,Equipment::MotorShed,BoardConcrete,"board-concrete",
        {.62f,.67f,.66f,1},{.41f,.46f,.46f,1},{.61f,.69f,.51f,1},4.65f,.49f,4690.f,3,false},
    {"PARTS AND TOOLS",Structure::Mezzanine,Equipment::PartsLoft,BattenCladding,"board-and-batten",
        {.77f,.70f,.55f,1},{.43f,.40f,.32f,1},{.80f,.67f,.34f,1},5.65f,.49f,4220.f,2,false},
    {"ELECTRICAL SERVICE",Structure::Ribbed,Equipment::Electrical,CorrugatedMetal,"corrugated-zinc",
        {.64f,.73f,.70f,1},{.42f,.49f,.46f,1},{.32f,.66f,.55f,1},4.41f,.52f,5060.f,2,false},
}};

void wallWindow(Art& a,V3 center,float width,float height,Color frame,unsigned panes) {
    a.cube(PressedSteel,center+V3{.015f,0,0},{.083f,height+.16f,width+.15f},frame);
    a.cube(CoolWindow,center-V3{.047f,0,0},{.018f,height,width},{.46f,.59f,.65f,1});
    for (unsigned i=1;i<panes;++i) {
        const float spacing=float(i)/float(panes)-.5f;
        a.cube(Steel,center+V3{-.068f,0,width*spacing},{.037f,height+.07f,.041f},frame);
    }
    for (float edge:{-1.f,1.f})
        a.cube(AnodizedTrim,center+V3{-.067f,edge*height*.505f,0},{.054f,.055f,width+.083f},frame);
}

void shell(Art& a,const WorkshopInterior& plan,const GarageSite& site) {
    const float h=plan.ceiling, x=plan.width, z=(plan.front+plan.rear)*.5f, d=plan.front-plan.rear;
    const float height=h+1.24f;
    a.cube(Ground,{0,-.17f,z},{x*2.f+.30f,.34f,d+.20f});
    a.cube(Roof,{0,height+.071f,z},{x*2.f+.38f,.144f,d+.22f},shadeGrey);
    for (float side:{-1.f,1.f}) {
        a.cube(plan.wall,{x*side,height*.50f,z},{.17f,height,d},plan.masonry);
        a.cube(Charcoal,{(x-.094f)*side,.11f,z},{.055f,.23f,d},shadeGrey);
    }
    a.cube(plan.wall,{0,height*.50f,plan.rear},{x*2.f,height,.18f},plan.masonry);
    a.cube(plan.wall,{0,height*.50f,plan.front},{x*2.f,height,.18f},plan.masonry);
    const float doorWidth=2.f*site.entranceHalfWidth()-.12f;
    a.cube(Charcoal,{0,1.66f,plan.front-.112f},{doorWidth+.26f,3.55f,.11f},shadeGrey);
    const bool farm=plan.equipment==Equipment::FarmBench;
    if (farm) {
        for (const float side:{-1.f,1.f}) {
            a.cube(Timber,{side*doorWidth*.246f,1.65f,plan.front-.189f},
                {doorWidth*.489f,3.24f,.11f},plan.masonry);
            a.beam(WeatheredMetal,{side*.27f,.22f,plan.front-.253f},
                {side*(doorWidth*.5f-.19f),3.12f,plan.front-.253f},.10f,.12f,plan.accent);
        }
    } else for (unsigned slat=0;slat<17u;++slat) {
        const float y=.105f+float(slat)*.192f;
        a.cube(PressedSteel,{0,y,plan.front-.181f},{doorWidth,.173f,.078f},
            colored(plan.masonry,slat%3u==0u?.90f:1.04f));
    }
    for (float side:{-1.f,1.f}) {
        a.cube(Steel,{side*(doorWidth*.5f+.051f),1.71f,plan.front-.239f},{.104f,3.42f,.12f},steelGrey);
        a.cyl(Accent,{side*(doorWidth*.5f+.31f),.49f,plan.front-.46f},{.15f,.98f,.15f},aislePaint);
    }
    a.cube(SignHousing,{0,3.74f,plan.front-.143f},{1.13f,.35f,.12f},shadeGrey);
    lettering(a,White,"EXIT",{0,3.74f,plan.front-.211f},{-1,0,0},{0,1,0},.050f,warmWhite);
}

void structures(Art& a,const WorkshopInterior& plan) {
    const float x=plan.width, h=plan.ceiling, z=(plan.front+plan.rear)*.5f, d=plan.front-plan.rear;
    const bool timber=plan.structure==Structure::TimberTruss;
    const bool vault=plan.structure==Structure::Vault;
    const bool lean=plan.structure==Structure::LeanTo;
    const bool gantry=plan.structure==Structure::Gantry || plan.structure==Structure::Sawtooth;
    const auto support=timber?Timber:vault?RusticatedStone:Steel;
    const auto framing=timber?plan.masonry:plan.accent;
    const unsigned bays=timber || gantry?4u:3u;
    for (unsigned i=0;i<bays;++i) {
        const float station=plan.rear+d*(float(i)+.51f)/float(bays);
        const float high=h+.87f;
        const V3 left{-x+.16f,h-.09f,station},right{x-.16f,lean?high:h-.09f,station};
        if (vault) {
            constexpr unsigned pieces=12u;
            std::array<V3,pieces+1u> arch;
            for (unsigned j=0;j<=pieces;++j) {
                const float f=float(j)/float(pieces);
                arch[j]={rf::mix(left.x,right.x,f),left.y-.82f+1.64f*std::sin(f*rf::pi),station};
            }
            for (unsigned j=1;j<=pieces;++j)
                a.beam(support,arch[j-1u],arch[j],.24f,.59f,plan.masonry);
        } else if (lean) {
            a.beam(Steel,left,right,.19f,.22f,framing);
            a.cube(WeatheredMetal,{0,h+.64f,station-.34f},{x*2.f,.23f,.11f},shadeGrey,.19f);
        } else if (gantry || timber) {
            const V3 ridge{timber?0.f:-x*.23f,high,station};
            a.beam(support,left,right,.18f,.23f,framing);
            a.beam(support,left,ridge,.16f,.21f,framing);
            a.beam(support,ridge,right,.16f,.21f,framing);
            a.beam(support,ridge,{0,h-.09f,station},.19f,.16f,framing);
            for (float direction:{-1.f,1.f})
                a.beam(support,{direction*x*.48f,h-.09f,station},ridge,.12f,.15f,framing);
        } else {
            a.beam(Steel,left,right,.18f,.23f,framing);
            for (float direction:{-1.f,1.f})
                a.beam(Steel,{direction*(x-.16f),h-.91f,station},
                    {direction*(x-1.11f),h-.09f,station},.115f,.158f,framing);
        }
        for (float side:{-1.f,1.f}) {
            const float edge=side*(x-.137f);
            a.cube(support,{edge,h*.48f,station},{.19f,h*.96f,.26f},framing);
            a.cube(Steel,{edge,.109f,station},{.33f,.216f,.42f},shadeGrey);
        }
    }
    if (gantry) {
        for (float side:{-1.f,1.f})
            a.beam(WeatheredMetal,{side*(x-.88f),h-.57f,plan.rear+.13f},
                {side*(x-.88f),h-.57f,plan.front-.13f},.28f,.26f,plan.accent);
        const float travel=plan.rear+d*.32f;
        a.beam(Accent,{-x+.92f,h-.86f,travel},{x-.92f,h-.86f,travel},.32f,.46f,plan.accent);
        a.cube(Steel,{x*.70f,h-1.19f,travel},{.70f,.35f,.51f},shadeGrey);
        a.beam(Steel,{x*.70f,h-1.19f,travel},{x*.70f,h-2.03f,travel},.043f,.043f,steelGrey);
        a.rounded(Steel,{x*.70f,h-2.03f,travel},{.18f,.15f,.08f},steelGrey);
    }
    if (plan.structure==Structure::Gallery || plan.structure==Structure::Clerestory) {
        const bool gallery=plan.structure==Structure::Gallery;
        const unsigned columns=gallery?4u:5u;
        for (unsigned i=0;i<columns;++i) {
            const float cell=d/float(columns);
            wallWindow(a,{x-.12f,gallery?3.70f:4.15f,plan.rear+(float(i)+.5f)*cell},
                cell-.15f,gallery?1.69f:.91f,shadeGrey,gallery?2u:3u);
        }
    } else if (vault || timber) {
        wallWindow(a,{x-.12f,2.50f,z-d*.32f},2.33f,1.44f,framing,timber?3u:2u);
    }
}

void finishFloor(Art& a,const WorkshopInterior& plan,WorkshopRoom role) {
    const Color layout=plan.smoothFloor?plan.accent:aislePaint;
    const float length=plan.front-plan.rear;
    const float edge=plan.width*.64f;
    const float width=role==WorkshopRoom::Paint?.041f:.073f;
    for (float side:{-1.f,1.f}) {
        const float x=edge*side;
        a.cube(White,{x,.008f,0},{width,.013f,length*.77f},layout);
        for (unsigned i=0;i<8u;++i)
            a.cube(White,{x+side*.26f,.008f,plan.rear+1.36f+float(i)*.27f},
                {.37f,.013f,.064f},layout,.60f*side);
    }
    constexpr float drain=-3.18f;
    a.cube(Charcoal,{0,.006f,drain},{7.26f,.014f,.178f},shadeGrey);
    for (int i=-27;i<=27;++i)
        a.cube(Steel,{float(i)*.132f,.014f,drain},{.018f,.012f,.143f},steelGrey);
}

void stationSigns(Art& a,const WorkshopInterior& plan,const GarageSite& site) {
    const V3 wall{plan.width-.115f,2.86f,-1.89f};
    const float width=std::min(5.45f,plan.front-plan.rear-2.f);
    a.cube(SignHousing,wall,{.10f,1.14f,width},shadeGrey);
    a.cube(Accent,wall+V3{-.059f,-.41f,0},{.022f,.036f,width-.46f},plan.accent);
    const V3 face=wall-V3{.060f,0,0};
    lettering(a,SignWhite,site.label(),face+V3{0,.17f,0},{0,0,1},{0,1,0},
        std::min(.081f,(width-.40f)/(6.f*float(site.label().size()))),warmWhite);
    lettering(a,SignWhite,plan.station,face+V3{0,-.17f,0},{0,0,1},{0,1,0},.044f,plan.accent);
}

void lights(Art& a,const WorkshopInterior& plan,WorkshopRoom role) {
    std::array<StudioPanel,6> panels{};
    const float height=plan.ceiling-.34f;
    const float kelvin=role==WorkshopRoom::Paint?5650.f:plan.temperature;
    for (unsigned i=0;i<plan.rows;++i) {
        const float x=rf::mix(-3.85f,3.85f,float(i)/float(plan.rows-1u));
        const float z=i%2u==0u?.87f:-1.72f;
        panels[i]={{x,height,z},plan.rows>3u?.54f:.38f,plan.rows>2u?1.77f:1.51f,kelvin,
            615.f,4.0f,i%2u==0u?NeutralDiffuser:CoolDiffuser};
    }
    panels[plan.rows]={{0,height,3.95f},1.42f,.385f,kelvin-240.f,610.f,3.6f,NeutralDiffuser};
    panels[plan.rows+1u]={{plan.width*.57f,height-.24f,plan.rear+1.38f},.42f,.96f,kelvin+320.f,
        600.f,3.2f,CoolDiffuser};
    installStudioLights(a,std::span(panels).first(plan.rows+2u),{0,.77f,0},
        colored(plan.masonry,.45f));
    const V3 task{plan.width-3.54f,height-.27f,-.21f};
    const auto workLamp=gfx::lightColorTemperature(kelvin-80.f);
    a.art.lights.push_back(gfx::spotLightLumens(task,{.82f,-.44f,-.35f},830.f,9.f,.43f,.96f,workLamp));
    a.art.lights.push_back(gfx::spotLightLumens({-.52f,height-.27f,1.66f},
        {-.12f,-.39f,-.91f},730.f,13.f,.43f,.92f,workLamp));
}

} // namespace

WorldArt buildWorkshopInterior(gfx::Renderer& renderer,const GarageSite& site,WorkshopRoom requested) {
    const auto branch=site.workshopBranch();
    if (branch==WorkshopBranch::Count) return buildGarage(renderer,requested);
    auto plan=interiors[unsigned(branch)];
    plan.width=site.buildingHalfWidth()-.11f;
    const float setback=rf::dot(site.door-site.stall(),site.outward);
    plan.rear=setback-site.buildingDepth()+.11f;
    plan.front=setback-.11f;
    const WorkshopRoom role=site.kind==Facility::BodyWorks?
        (requested==WorkshopRoom::Paint?WorkshopRoom::Paint:WorkshopRoom::Body):
        (site.kind==Facility::Repair?WorkshopRoom::Repair:WorkshopRoom::Performance);
    Art a(renderer,plan.accent);
    const auto assets=rf::executableDirectory()/"assets"/"glassport";
    workshopMaterials(a,assets,true);
    const auto bind=[&](Finish slot,const char* name,Color color,float rough,float tile,float normal) {
        a.material(slot,color,rough);
        bindFinish(a,slot,preparedFinish(a,assets/"materials",name,false,false,256).surface,tile,normal);
    };
    bind(plan.wall,plan.wallTexture,warmWhite,.79f,1.72f,.42f);
    if (plan.wall!=PressedSteel) bind(PressedSteel,"pressed-steel",warmWhite,.57f,1.4f,.30f);
    if (plan.wall!=Timber) bind(Timber,"weathered-timber",warmWhite,.84f,1.66f,.44f);
    const bool paint=role==WorkshopRoom::Paint;
    bind(Ground,paint || plan.smoothFloor?"kitchen-tile":"board-concrete",plan.floor,
        plan.smoothFloor?.58f:.91f,paint || plan.smoothFloor?2.45f:2.90f,.40f);
    a.finish[Ground].castShadow=false;
    a.finish[Ground].clearcoat=plan.smoothFloor?.25f:.05f;
    a.finish[Ground].clearcoatRoughness=.36f;
    a.finish[SignWhite].emissive={.064f,.061f,.060f,1};
    if (paint) bind(InteriorTile,"kitchen-tile",warmWhite,.46f,1.24f,.26f);
    a.art.environment=lighting();
    auto& env=a.art.environment;
    env.atmosphere.enabled=false;
    env.fogDensity=0.f;
    env.imageLightingWeight=.83f;
    env.imageBackgroundWeight=0.f;
    env.sunDirection={-.55f,.80f,.24f};
    env.sunIntensity=plan.daylight;
    env.sunColor=warmWhite;
    env.ambientIntensity=.70f;
    env.skyColor={.25f,.31f,.35f,1};
    env.shadowDistance=22.f;
    env.bloomScale=.54f;
    a.art.probes.push_back({660u+unsigned(branch),{0,2.25f,-.64f},
        {plan.width,plan.ceiling,plan.front-plan.rear},0,175,2.30f});
    shell(a,plan,site);
    structures(a,plan);
    finishFloor(a,plan,role);
    stationSigns(a,plan,site);
    furnishWorkshop(a,plan,role);
    lights(a,plan,role);
    a.flush();
    return std::move(a.art);
}

} // namespace relay::scenery

namespace relay {

WorkshopCameraBounds workshopCameraBounds(const GarageSite& site) {
    const auto branch=site.workshopBranch();
    const float height=branch==WorkshopBranch::Count?4.1f:scenery::interiors[unsigned(branch)].ceiling;
    const float width=site.buildingHalfWidth()-.50f;
    const float door=rf::dot(site.door-site.stall(),site.outward);
    return {{-width,.22f,door-site.buildingDepth()+.46f},{width,height-.44f,door-.47f}};
}

} // namespace relay
