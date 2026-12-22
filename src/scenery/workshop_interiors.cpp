#include "workshop_interiors.hpp"
#include "facilities.hpp"
#include "materials.hpp"
#include "workshop_lighting.hpp"

#include <frontier/platform.hpp>

namespace relay::scenery {
namespace {

using Structure=WorkshopStructure;
constexpr Color warmWhite{.92f,.89f,.82f,1}, steelGrey{.53f,.59f,.61f,1},
    shadeGrey{.32f,.37f,.40f,1}, aislePaint{.88f,.72f,.22f,1};

constexpr std::array<WorkshopInterior,unsigned(WorkshopBranch::Count)> interiors{{
    {"INERTIA DYNO",Structure::Sawtooth,RedBrick,"red-brick",
        {.66f,.45f,.34f,1},{.39f,.39f,.37f,1},{.86f,.52f,.26f,1},5.55f,.52f,4325.f,3,false},
    {"TIRES & BRAKES",Structure::LeanTo,PaintedCladding,"painted-clapboard",
        {.65f,.78f,.75f,1},{.49f,.50f,.47f,1},{.13f,.64f,.60f,1},4.52f,.46f,4890.f,2,false},
    {"RALLY SETUP",Structure::Mezzanine,BoardConcrete,"board-concrete",
        {.74f,.79f,.81f,1},{.34f,.45f,.50f,1},{.21f,.54f,.85f,1},5.50f,.48f,5290.f,3,true},
    {"POWERTRAIN CALIBRATION",Structure::Gallery,InteriorAcoustic,"acoustic-panels",
        {.49f,.58f,.61f,1},{.23f,.31f,.34f,1},{.48f,.80f,.76f,1},6.40f,.69f,5460.f,4,true},
    {"FARM WORKBENCH",Structure::TimberTruss,BattenCladding,"board-and-batten",
        {.62f,.51f,.37f,1},{.46f,.40f,.33f,1},{.51f,.59f,.29f,1},4.35f,.48f,3970.f,2,false},
    {"PANEL AND PAINT",Structure::Clerestory,CorrugatedMetal,"corrugated-zinc",
        {.60f,.70f,.75f,1},{.46f,.53f,.54f,1},{.22f,.64f,.75f,1},5.30f,.59f,5340.f,3,true},
    {"PREPARATION BAY",Structure::Vault,RusticatedStone,"rusticated-stone",
        {.69f,.70f,.67f,1},{.47f,.46f,.42f,1},{.51f,.56f,.68f,1},4.51f,.43f,4650.f,2,false},
    {"COACHWORK STUDIO",Structure::TimberTruss,Timber,"weathered-timber",
        {.76f,.58f,.39f,1},{.49f,.52f,.47f,1},{.52f,.70f,.42f,1},5.45f,.68f,5110.f,3,true},
    {"FABRICATION AND ALIGNMENT",Structure::Gantry,SootBrick,"soot-brick",
        {.58f,.43f,.36f,1},{.37f,.38f,.37f,1},{.89f,.52f,.21f,1},6.32f,.51f,4520.f,4,true},
    {"FINISH PREPARATION",Structure::LeanTo,CreamBrick,"cream-brick",
        {.87f,.78f,.62f,1},{.48f,.45f,.40f,1},{.75f,.30f,.22f,1},4.35f,.52f,5130.f,2,false},
    {"FLEET LIFT",Structure::Ribbed,PressedSteel,"pressed-steel",
        {.58f,.65f,.71f,1},{.43f,.44f,.42f,1},{.27f,.53f,.70f,1},5.30f,.46f,4670.f,3,false},
    {"GENERAL SERVICE",Structure::Vault,RedBrick,"red-brick",
        {.66f,.52f,.42f,1},{.45f,.42f,.38f,1},{.76f,.48f,.28f,1},4.45f,.47f,3850.f,2,false},
    {"MECHANICAL SERVICE",Structure::LeanTo,BoardConcrete,"board-concrete",
        {.62f,.67f,.66f,1},{.41f,.46f,.46f,1},{.61f,.69f,.51f,1},4.65f,.49f,4690.f,3,false},
    {"PARTS AND TOOLS",Structure::Mezzanine,BattenCladding,"board-and-batten",
        {.77f,.70f,.55f,1},{.43f,.40f,.32f,1},{.80f,.67f,.34f,1},5.65f,.49f,4220.f,2,false},
    {"ELECTRICAL SERVICE",Structure::Ribbed,CorrugatedMetal,"corrugated-zinc",
        {.64f,.73f,.70f,1},{.42f,.49f,.46f,1},{.32f,.66f,.55f,1},4.41f,.52f,5060.f,2,false},
    {"CEDAR PASS CHASSIS",Structure::TimberTruss,BattenCladding,"board-and-batten",
        {.60f,.45f,.34f,1},{.40f,.42f,.39f,1},{.24f,.62f,.50f,1},4.75f,.48f,4220.f,2,false},
    {"SUMMIT ALIGNMENT",Structure::Vault,CreamBrick,"cream-brick",
        {.83f,.75f,.62f,1},{.53f,.48f,.44f,1},{.87f,.39f,.17f,1},4.88f,.46f,4470.f,2,false},
    {"ORCHARD DYNO CELL",Structure::Gallery,InteriorAcoustic,"acoustic-panels",
        {.51f,.54f,.56f,1},{.28f,.29f,.30f,1},{.85f,.24f,.16f,1},6.10f,.63f,5360.f,4,true},
    {"NORTH SHORE MOTORSPORT",Structure::Sawtooth,BoardConcrete,"board-concrete",
        {.64f,.71f,.76f,1},{.31f,.42f,.53f,1},{.18f,.54f,.75f,1},5.38f,.53f,4980.f,3,true},
}};

struct PreviewWorkshop {
    std::string_view name;
    WorkshopInterior style;
    WorkshopFloorPlan plan;
};

constexpr auto previewWorkshops=[] {
    using enum BayUse;
    using enum BayAisle;
    using enum BayRow;
    return std::array<PreviewWorkshop,unsigned(WorkshopRoom::Count)>{{
        {"Relay Engineering",{"CALIBRATION & TRACK SETUP",Structure::Gallery,BoardConcrete,"board-concrete",
            {.65f,.73f,.76f,1},{.29f,.33f,.36f,1},{.74f,.91f,.42f,1},6.25f,.66f,4930.f,4,true},
            {{{Dyno,Right,Rear},{Loft,Left,Rear},{Diagnostics,Right,Entry},{Tires,Left,Entry}}}},
        {"Relay Fabrication",{"METALWORK & PANEL FITTING",Structure::Gantry,SootBrick,"soot-brick",
            {.66f,.49f,.41f,1},{.36f,.38f,.37f,1},{.90f,.53f,.25f,1},6.05f,.59f,4260.f,3,false},
            {{{Fabrication,Right,Rear},{Alignment,Left,Rear},{Panel,Right,Entry},{Parts,Left,Entry}}}},
        {"Relay Finish Studio",{"COLOR MIXING & REFINISHING",Structure::Clerestory,PaintedCladding,"painted-clapboard",
            {.83f,.90f,.93f,1},{.53f,.60f,.62f,1},{.33f,.66f,.85f,1},5.65f,.69f,5600.f,4,true},
            {{{Spray,Right,Rear},{Spray,Left,Rear},{Mixing,Right,Entry},{Panel,Left,Entry}}}},
        {"Relay Service Annex",{"VEHICLE INSPECTION & REPAIR",Structure::Ribbed,PressedSteel,"pressed-steel",
            {.60f,.68f,.71f,1},{.39f,.42f,.42f,1},{.80f,.53f,.28f,1},5.35f,.48f,4600.f,3,false},
            {{{Lift,Right,Rear},{Parts,Left,Rear},{Diagnostics,Right,Entry},{Compressor,Left,Entry}}}}
    }};
}();
constexpr WorkshopFloor previewFloor{10.84f,-10.65f,10.22f};

using RoofSection=std::vector<std::pair<float,float>>;
RoofSection roofSection(Structure style) {
    switch (style) {
    case Structure::Gantry: return {{-1.f,0.f},{-.11f,1.60f},{1.f,0.f}};
    case Structure::LeanTo: return {{-1.f,.04f},{1.f,.88f}};
    case Structure::Mezzanine: return {{-1.f,0.f},{0.f,1.16f},{1.f,0.f}};
    case Structure::Gallery: return {{-1.f,.16f},{-.62f,.16f},{-.45f,.73f},{.43f,.73f},{.60f,.16f},{1.f,.16f}};
    case Structure::TimberTruss: return {{-1.f,0.f},{-.60f,.92f},{0.f,1.39f},{.60f,.92f},{1.f,0.f}};
    case Structure::Clerestory: return {{-1.f,.05f},{-.24f,.16f},{-.24f,1.13f},{.62f,1.13f},{1.f,.72f}};
    case Structure::Sawtooth: return {{-1.f,0.f},{-.33f,1.02f},{-.33f,0.f},{.33f,1.02f},{.33f,0.f},{1.f,1.02f}};
    case Structure::Ribbed: return {{-1.f,.62f},{0.f,.04f},{1.f,.62f}};
    case Structure::Vault: {
        RoofSection result;
        constexpr unsigned count=12;
        for (unsigned i=0;i<=count;++i) {
            const float p=float(i)/float(count);
            result.emplace_back(2.f*p-1.f,1.21f*std::sin(p*rf::pi));
        }
        return result;
    }
    }
    return {};
}

void roofAndWalls(Art& a,const WorkshopInterior& style,WorkshopFloor floor) {
    const auto section=roofSection(style.structure);
    const float h=style.ceiling,w=floor.halfWidth,length=floor.front-floor.rear;
    const float z=(floor.front+floor.rear)*.5f;
    const bool timber=style.structure==Structure::TimberTruss;
    const bool masonry=style.structure==Structure::Vault;
    const auto framing=timber?Timber:masonry?RusticatedStone:Steel;
    const Color frame=timber?colored(style.masonry,1.15f):masonry?style.masonry:colored(style.accent,.74f);
    a.cube(Ground,{0,-.17f,z},{w*2.f+.14f,.34f,length+.17f});
    const float leftHeight=h+section.front().second,rightHeight=h+section.back().second;
    a.cube(style.wall,{-w,leftHeight*.5f,z},{.17f,leftHeight,length},style.masonry);
    a.cube(style.wall,{w,rightHeight*.5f,z},{.17f,rightHeight,length},style.masonry);
    for (const float end:{floor.rear,floor.front})
        a.cube(style.wall,{0,h*.5f,end},{w*2.f-.17f,h,.17f},style.masonry);
    for (const float side:{-1.f,1.f}) {
        const float x=side*(w-.094f);
        a.cube(Charcoal,{x,.19f,z},{.022f,.38f,length-.19f},shadeGrey);
        a.cube(PressedSteel,{x,.405f,z},{.025f,.039f,length-.19f},colored(style.accent,.67f));
    }
    for (std::size_t i=1;i<section.size();++i) {
        const auto [l,low]=section[i-1];
        const auto [r,high]=section[i];
        const auto at=[&](float x,float offset,float zAt) { return V3{w*x,h+offset,zAt}; };
        const bool skylight=l==r;
        const auto normal=skylight?V3{high>low?-1.f:1.f,0,0}:V3{0,-1,0};
        a.bucket[skylight?CoolWindow:Roof].quad(at(l,low,floor.rear),at(r,high,floor.rear),
            at(r,high,floor.front),at(l,low,floor.front),skylight?Color{.52f,.70f,.76f,1}:shadeGrey,normal);
        for (const float end:{floor.rear+.086f,floor.front-.086f}) {
            const auto inner=V3{0,0,end<z?1.f:-1.f};
            if (r-l<.001f) continue;
            if (low>.001f) a.bucket[style.wall].triangle(at(l,0.f,end),at(r,0.f,end),at(l,low,end),style.masonry,inner);
            if (high>.001f) a.bucket[style.wall].triangle(at(r,0.f,end),at(r,high,end),at(l,low,end),style.masonry,inner);
        }
    }
    const unsigned spanCount=style.structure==Structure::Gallery?3u:masonry?5u:4u;
    for (unsigned i=0;i<spanCount;++i) {
        const float station=floor.rear+length*(float(i)+.51f)/float(spanCount);
        for (std::size_t j=1;j<section.size();++j) {
            const auto [l,low]=section[j-1];
            const auto [r,high]=section[j];
            a.beam(framing,{l*(w-.09f),h+low-.11f,station},{r*(w-.09f),h+high-.11f,station},
                masonry?.26f:.16f,masonry?.40f:.19f,frame);
        }
        for (const float side:{-1.f,1.f}) {
            const float top=side<0.f?leftHeight:rightHeight;
            const float x=side*(w-.18f);
            a.cube(framing,{x,top*.49f,station},{.19f,top*.98f,.20f},frame);
            a.cube(Steel,{x,.08f,station},{.35f,.16f,.34f},steelGrey);
        }
        if (timber || style.structure==Structure::Gantry) {
            a.beam(framing,{-w+.15f,h-.12f,station},{w-.15f,h-.12f,station},.19f,.24f,frame);
            for (float side:{-1.f,1.f})
                a.beam(framing,{side*w*.62f,h-.12f,station},{0,h+.95f,station},.125f,.14f,frame);
        }
    }
    if (style.structure==Structure::Gantry || style.structure==Structure::Sawtooth) {
        const float station=floor.rear+length*.29f;
        for (const float side:{-1.f,1.f})
            a.beam(WeatheredMetal,{side*(w-.70f),h-.71f,floor.rear+.11f},
                {side*(w-.70f),h-.71f,floor.front-.11f},.23f,.27f,frame);
        a.beam(Accent,{-w+.73f,h-.83f,station},{w-.73f,h-.83f,station},.26f,.37f,style.accent);
        a.cube(WeatheredMetal,{w*.61f,h-1.10f,station},{.64f,.30f,.39f},steelGrey);
        a.beam(Steel,{w*.61f,h-1.22f,station},{w*.61f,h-1.80f,station},.038f,.032f,steelGrey);
        a.rounded(Steel,{w*.61f,h-1.80f,station},{.14f,.12f,.079f},steelGrey);
    }
}

void loadingDoor(Art& a,const WorkshopInterior& style,float z,float width) {
    const bool timber=style.structure==Structure::TimberTruss;
    a.cube(Charcoal,{0,1.65f,z-.125f},{width+.24f,3.54f,.093f},shadeGrey);
    if (timber) {
        for (const float side:{-1.f,1.f}) {
            a.cube(Timber,{side*width*.248f,1.65f,z-.195f},{width*.486f,3.24f,.092f},style.masonry);
            a.beam(WeatheredMetal,{side*.27f,.22f,z-.25f},
                {side*(width*.5f-.19f),3.12f,z-.25f},.10f,.12f,style.accent);
        }
    } else for (unsigned slat=0;slat<17u;++slat) {
        const float y=.105f+float(slat)*.192f;
        a.cube(PressedSteel,{0,y,z-.19f},{width,.174f,.061f},
            colored(style.masonry,slat%3u==0u?.90f:1.04f));
    }
    for (const float side:{-1.f,1.f}) {
        a.cube(Steel,{side*(width*.5f+.051f),1.71f,z-.237f},{.103f,3.42f,.12f},steelGrey);
        a.cyl(Accent,{side*(width*.5f+.29f),.49f,z-.42f},{.14f,.98f,.14f},aislePaint);
    }
    a.cube(SignHousing,{0,3.71f,z-.134f},{1.16f,.35f,.094f},shadeGrey);
    lettering(a,SignWhite,"EXIT",{0,3.71f,z-.185f},{-1,0,0},{0,1,0},.050f,warmWhite);
}

void finishFloor(Art& a,const WorkshopInterior& style,WorkshopFloor floor) {
    const Color line=style.smoothFloor?style.accent:aislePaint;
    const float length=floor.front-floor.rear;
    const float z=(floor.front+floor.rear)*.5f;
    for (const float side:{-1.f,1.f}) {
        const float x=side*(workshopDriveHalfWidth-.12f);
        a.cube(White,{x,.007f,z},{.056f,.012f,length-.89f},line);
        for (const float end:{-2.72f,2.77f})
            a.cube(White,{x-side*.29f,.008f,end},{.51f,.012f,.056f},line);
        for (unsigned i=0;i<5;++i) {
            const float station=floor.front-.67f-float(i)*.27f;
            a.cube(White,{x+side*.30f,.007f,station},{.36f,.012f,.055f},line,side*.54f);
        }
    }
    const float drain=floor.front-2.35f;
    a.cube(Charcoal,{0,.005f,drain},{workshopDriveHalfWidth*1.72f,.009f,.172f},shadeGrey);
    for (int i=-14;i<=14;++i)
        a.cube(Steel,{float(i)*.125f,.012f,drain},{.018f,.012f,.134f},steelGrey);
}

void serviceWalls(Art& a,const WorkshopInterior& style,WorkshopFloor floor,WorkshopRoom role) {
    const float length=floor.front-floor.rear, middle=(floor.rear+floor.front)*.5f;
    const bool clean=role==WorkshopRoom::Paint || style.structure==Structure::Gallery;
    const auto tray=style.structure==Structure::TimberTruss?CopperPanel:Galvanized;
    for (const float side:{-1.f,1.f}) {
        const float wall=side*(floor.halfWidth-.107f);
        const auto beside=[&](float depth,float y,float z) { return V3{wall-side*depth,y,z}; };
        const float railHeight=clean?2.54f:2.37f;
        const V3 start=beside(.098f,railHeight,floor.rear+.51f),end=beside(.098f,railHeight,floor.front-.48f);
        a.beam(tray,start,end,.084f,.083f,clean?steelGrey:colored(style.accent,.67f));
        if (clean) {
            a.cube(PressedSteel,beside(.011f,.94f,middle),{.027f,1.05f,length-.23f},steelGrey);
            a.cube(NeutralDiffuser,beside(.051f,2.77f,middle-.28f),{.029f,.055f,length*.78f},warmWhite);
        }
        for (const float station:{.23f,.50f,.77f}) {
            const float z=floor.rear+length*station;
            a.pipe(tray,std::array{beside(.098f,railHeight,z-.23f),beside(.098f,railHeight,z),
                beside(.098f,railHeight-.13f,z+.14f),beside(.098f,1.41f,z+.14f)},.029f,steelGrey);
            a.rounded(PressedSteel,beside(.066f,1.38f,z+.14f),{.112f,.31f,.32f},style.accent);
            a.cube(SignHousing,beside(.126f,1.43f,z+.14f),{.016f,.105f,.225f},shadeGrey);
            for (const float offset:{-.078f,.078f})
                a.cube(NeutralDiffuser,beside(.138f,1.43f,z+.14f+offset),{.015f,.034f,.036f},style.accent);
            if (!clean) {
                constexpr unsigned points=15;
                std::array<V3,points> line;
                for (unsigned i=0;i<points;++i) {
                    const float angle=2.f*rf::pi*float(i)/float(points-1);
                    line[i]=beside(.171f,1.18f+.21f*std::cos(angle),z-.37f+.24f*std::sin(angle));
                }
                a.pipe(Rubber,line,.033f,{.59f,.42f,.22f,1});
                a.cube(Steel,beside(.141f,1.36f,z-.37f),{.10f,.075f,.15f},steelGrey);
            }
        }
    }
}

void identification(Art& a,const WorkshopInterior& style,WorkshopFloor floor,std::string_view name) {
    const float width=std::min(7.10f,floor.halfWidth*1.04f);
    const V3 board{0,std::min(style.ceiling-.46f,3.74f),floor.rear+.15f};
    a.cube(SignHousing,board,{width,1.02f,.11f},shadeGrey);
    a.cube(Accent,board+V3{0,-.443f,.059f},{width-.08f,.041f,.029f},style.accent);
    const auto titleSize=std::min(.089f,(width-.40f)/(6.f*float(name.size())));
    lettering(a,SignWhite,name,board+V3{0,.156f,.068f},{1,0,0},{0,1,0},titleSize,warmWhite);
    lettering(a,SignWhite,style.station,board+V3{0,-.169f,.068f},{1,0,0},{0,1,0},.045f,style.accent);
}

void lightingFixtures(Art& a,const WorkshopInterior& style,std::span<const WorkshopBay> bays,WorkshopRoom role,
                      unsigned variation) {
    const bool paint=role==WorkshopRoom::Paint || std::ranges::any_of(bays,[](const WorkshopBay& bay) {
        return bay.use==BayUse::Spray;
    });
    const float kelvin=paint?5510.f:style.temperature;
    const float height=style.ceiling-.77f;
    auto panels=workshopCeiling(a,paint?WorkshopRoom::Paint:role,variation,{0,height,-.10f},kelvin);
    for (unsigned i=0;i<style.rows;++i) {
        const auto& spot=bays[i].center;
        const auto size=bays[i].halfExtent();
        auto& task=panels.emplace_back(StudioPanel{{spot.x,height+.29f,spot.z},
            std::min(.46f,size.x*.81f),std::min(1.16f,size.z*.78f),kelvin+80.f*float(i),416.f,2.62f,NeutralDiffuser});
        a.beam(Galvanized,task.position+V3{0,.13f,0},task.position+V3{0,.52f,0},.023f,.023f);
    }
    installStudioLights(a,panels,{0,.76f,0},colored(style.masonry,.46f));
}

WorldArt buildInterior(gfx::Renderer& renderer,const WorkshopInterior& style,WorkshopFloor floor,
        const WorkshopFloorPlan& plan,std::string_view name,WorkshopRoom role,float entranceWidth,unsigned probe) {
    Art a(renderer,style.accent);
    const auto assets=rf::executableDirectory()/"assets"/"glassport";
    workshopMaterials(a,assets,true);
    const auto bind=[&](Finish slot,const char* name,Color color,float rough,float tile,float normal) {
        a.material(slot,color,rough);
        bindFinish(a,slot,preparedFinish(a,assets/"materials",name,false,256).surface,tile,normal);
    };
    bind(style.wall,style.wallTexture,warmWhite,.79f,1.72f,.42f);
    if (style.wall!=PressedSteel) bind(PressedSteel,"pressed-steel",warmWhite,.59f,1.4f,.30f);
    if (style.wall!=Timber) bind(Timber,"weathered-timber",warmWhite,.82f,1.66f,.42f);
    bind(Ground,"board-concrete",style.floor,style.smoothFloor?.58f:.91f,style.smoothFloor?2.45f:2.90f,.37f);
    a.finish[Ground].castShadow=false;
    a.finish[Ground].clearcoat=style.smoothFloor?.22f:.04f;
    a.finish[Ground].clearcoatRoughness=.36f;
    a.finish[SignWhite].emissive={.064f,.061f,.060f,1};
    if (std::ranges::any_of(plan,[](const BaySlot& bay) { return bay.use==BayUse::Spray; }))
        bind(InteriorTile,"kitchen-tile",warmWhite,.48f,1.24f,.25f);
    auto& env=a.art.environment;
    env=lighting();
    env.atmosphere.enabled=false;
    env.fogDensity=0.f;
    env.imageLightingWeight=.85f;
    env.imageBackgroundWeight=0.f;
    env.sunDirection={-.55f,.80f,.24f};
    env.sunIntensity=style.daylight;
    env.sunColor=warmWhite;
    env.ambientIntensity=.70f;
    env.skyColor={.25f,.31f,.35f,1};
    env.shadowDistance=24.f;
    env.bloomScale=.54f;
    a.art.probes.push_back({probe,{0,2.25f,-.64f},{floor.halfWidth,style.ceiling,floor.front-floor.rear},0,175,2.3f});
    roofAndWalls(a,style,floor);
    loadingDoor(a,style,floor.front,entranceWidth);
    finishFloor(a,style,floor);
    serviceWalls(a,style,floor,role);
    identification(a,style,floor,name);
    const auto layout=placeWorkshopBays(floor,plan);
    for (const auto& bay:layout.active()) installWorkshopBay(a,bay,style.accent);
    lightingFixtures(a,style,layout.active(),role,probe);
    a.flush();
    return std::move(a.art);
}

} // namespace

WorldArt buildWorkshopInterior(gfx::Renderer& renderer,const GarageSite& site,WorkshopRoom role) {
    const auto branch=site.workshopBranch();
    return buildInterior(renderer,interiors[unsigned(branch)],workshopFloor(site),workshopFloorPlan(branch),
        site.label(),role,2.f*site.entranceHalfWidth()-.12f,660u+unsigned(branch));
}

WorldArt buildWorkshopInterior(gfx::Renderer& renderer,WorkshopRoom role) {
    const auto& preview=previewWorkshops[unsigned(role)];
    return buildInterior(renderer,preview.style,previewFloor,preview.plan,preview.name,role,6.70f,500u+unsigned(role));
}

WorkshopBays workshopViewBays(WorkshopRoom role,const GarageSite* site) {
    const auto floor=site?workshopFloor(*site):previewFloor;
    const auto& plan=site?workshopFloorPlan(site->workshopBranch()):previewWorkshops[unsigned(role)].plan;
    return placeWorkshopBays(floor,plan);
}

} // namespace relay::scenery

namespace relay {
namespace {
WorkshopCameraBounds cameraBounds(scenery::WorkshopFloor floor,float ceiling,const scenery::WorkshopFloorPlan& plan) {
    const float width=floor.halfWidth-.47f;
    return {{-width,.24f,floor.rear+.41f},{width,ceiling-.47f,floor.front-.41f},
        plan.front().aisle==scenery::BayAisle::Right?-1.f:1.f};
}
}

WorkshopCameraBounds workshopCameraBounds(const GarageSite& site) {
    const auto branch=site.workshopBranch();
    if (branch==WorkshopBranch::Count) return workshopCameraBounds(WorkshopRoom::Performance);
    return cameraBounds(scenery::workshopFloor(site),scenery::interiors[unsigned(branch)].ceiling,
        scenery::workshopFloorPlan(branch));
}

WorkshopCameraBounds workshopCameraBounds(WorkshopRoom role) {
    const auto& preview=scenery::previewWorkshops[unsigned(role)];
    return cameraBounds(scenery::previewFloor,preview.style.ceiling,preview.plan);
}

} // namespace relay
