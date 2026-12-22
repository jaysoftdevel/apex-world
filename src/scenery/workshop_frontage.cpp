#include "workshop_exterior.hpp"
#include "workshop_plan.hpp"
#include "workshop_advertising.hpp"

namespace relay::scenery {
namespace {

constexpr auto layouts=std::to_array<WorkshopExterior>({
    {RedBrick,BridgeSteel,{.69f,.47f,.37f,1},{.29f,.33f,.36f,1},{.94f,.65f,.27f,1},
        {RoofForm::Sawtooth,true,1.30f,-.5f},5.55f,.52f,1.82f,4,0,"ROLLING ROAD"},
    {HonedConcrete,PaintedCladding,{.83f,.79f,.67f,1},{.31f,.53f,.52f,1},{.71f,.91f,.86f,1},
        {RoofForm::Flat},4.52f,1.95f,1.57f,2,0,"TIRES AND ALIGNMENT"},
    {CorrugatedMetal,Galvanized,{.78f,.81f,.82f,1},{.40f,.51f,.64f,1},{.34f,.65f,.89f,1},
        {RoofForm::Gable,false,1.82f,.02f},5.38f,.46f,1.24f,3,0,"RALLY PREPARATION"},
    {BoardConcrete,AnodizedTrim,{.53f,.58f,.61f,1},{.23f,.31f,.36f,1},{.54f,.89f,.91f,1},
        {RoofForm::Flat},6.18f,.76f,2.77f,4,0,"PERFORMANCE LAB"},
    {BattenCladding,Timber,{.49f,.56f,.44f,1},{.43f,.34f,.24f,1},{.93f,.80f,.58f,1},
        {RoofForm::Gambrel,false,2.15f,-.08f},4.62f,.25f,1.04f,1,0,"SPRINGS AND SERVICE"},
    {RibbedConcrete,MarineSteel,{.66f,.74f,.74f,1},{.25f,.40f,.48f,1},{.42f,.85f,.88f,1},
        {RoofForm::Flat},5.68f,.78f,1.52f,4,1,"REFINISHING"},
    {RusticatedStone,AnodizedTrim,{.66f,.65f,.61f,1},{.35f,.38f,.42f,1},{.93f,.76f,.55f,1},
        {RoofForm::Hip,false,1.58f,-.2f},5.13f,.29f,1.55f,2,0,"COACHWORKS"},
    {BattenCladding,OxidizedZinc,{.68f,.53f,.40f,1},{.35f,.40f,.38f,1},{.93f,.79f,.53f,1},
        {RoofForm::Shed,false,1.90f,1.f},4.91f,1.27f,2.23f,3,0,"PANEL FITTING"},
    {SootBrick,WeatheredMetal,{.59f,.44f,.38f,1},{.36f,.42f,.40f,1},{.92f,.62f,.35f,1},
        {RoofForm::Sawtooth,false,1.38f,.5f},6.25f,.46f,1.83f,3,2,"METAL FABRICATION"},
    {HonedConcrete,PressedSteel,{.75f,.66f,.51f,1},{.53f,.34f,.28f,1},{.93f,.68f,.46f,1},
        {RoofForm::Flat},4.72f,.41f,1.26f,2,0,"REPAINT AND REPAIR"},
    {SilkSpandrel,MarineSteel,{.58f,.68f,.72f,1},{.36f,.43f,.54f,1},{.84f,.72f,.44f,1},
        {RoofForm::RaisedRidge,true,1.24f,.2f},5.20f,.95f,1.73f,3,1,"HARBOR SERVICE"},
    {RusticatedStone,Timber,{.71f,.62f,.49f,1},{.46f,.34f,.30f,1},{.95f,.77f,.51f,1},
        {RoofForm::Saltbox,false,1.91f,-.22f},4.62f,.44f,1.41f,1,0,"LOCAL REPAIRS"},
    {PressedSteel,Galvanized,{.65f,.69f,.71f,1},{.43f,.49f,.52f,1},{.96f,.75f,.29f,1},
        {RoofForm::Shed,true,1.24f,-.6f},4.93f,.82f,1.06f,4,0,"DIAGNOSTICS AND LIFT"},
    {CorrugatedMetal,WeatheredMetal,{.78f,.73f,.56f,1},{.52f,.47f,.35f,1},{.93f,.82f,.41f,1},
        {RoofForm::Gable,true,1.35f,.1f},5.18f,.31f,1.17f,2,0,"PARTS AND REPAIR"},
    {LimeRender,PaintedCladding,{.73f,.78f,.69f,1},{.35f,.58f,.54f,1},{.70f,.88f,.76f,1},
        {RoofForm::Terrace},4.51f,1.3f,1.49f,2,0,"COMMUNITY AUTO REPAIR"},
    {BattenCladding,AnodizedTrim,{.58f,.39f,.26f,1},{.20f,.30f,.29f,1},{.95f,.79f,.54f,1},
        {RoofForm::Shed,false,1.42f,1.f},4.75f,.45f,1.50f,3,0,"BRAKES AND SUSPENSION"},
    {CreamBrick,MarineSteel,{.89f,.78f,.62f,1},{.34f,.28f,.24f,1},{.96f,.55f,.26f,1},
        {RoofForm::Gable,true,1.28f,.1f},4.88f,.34f,1.25f,2,0,"WHEEL ALIGNMENT"},
    {SilkSpandrel,AnodizedTrim,{.46f,.49f,.52f,1},{.20f,.22f,.26f,1},{.99f,.38f,.26f,1},
        {RoofForm::RaisedRidge,true,1.12f,.1f},6.10f,.81f,2.38f,4,0,"DYNO AND ENGINE WORKS"},
    {RibbedConcrete,OxidizedZinc,{.71f,.79f,.84f,1},{.21f,.33f,.51f,1},{.52f,.87f,.95f,1},
        {RoofForm::Sawtooth,false,1.48f,.5f},5.38f,.55f,1.96f,3,0,"TRACK PREPARATION"},
});
static_assert(layouts.size()==unsigned(WorkshopBranch::Count));

void lightBox(Art& a,V3 center,float width,Color trim) {
    a.rounded(Charcoal,center,{width,.113f,.228f},trim);
    a.cube(WarmDiffuser,center-V3{0,.064f,0},{width-.075f,.024f,.156f});
}

void inspectionWindows(Art& a,V3 p,float w,float h,unsigned count,Color trim,Finish window) {
    a.cube(Charcoal,p,{w+.15f,h+.16f,.122f},trim);
    const float pitch=w/float(count);
    for (unsigned bay=0;bay<count;++bay) {
        const float x=p.x+(float(bay)+.5f)*pitch-w*.5f;
        a.cube(window,{x,p.y,p.z+.078f},{pitch-.062f,h,.04f},{.71f,.85f,.88f,1});
    }
    a.cube(AnodizedTrim,p+V3{0,-h*.5f-.056f,.092f},{w+.18f,.085f,.19f},trim);
}

void extractor(Art& a,V3 p,float scale,Color color) {
    a.cube(Galvanized,p+V3{0,.26f,0},{1.4f*scale,.52f,1.84f*scale},color);
    a.cube(PressedSteel,p+V3{0,.59f,0},{1.55f*scale,.21f,1.91f*scale},color);
    a.cyl(WeatheredMetal,p+V3{0,1.12f,0},{.60f*scale,1.07f,.60f*scale},color);
    a.cyl(Galvanized,p+V3{0,1.68f,0},{.82f*scale,.14f,.82f*scale},color);
}

void shopShutter(Art& a,V3 p,float width,float height,Color frame) {
    a.cube(Charcoal,p,{width+.23f,height+.21f,.1f},frame);
    a.cube(CorrugatedMetal,p+V3{0,0,.068f},{width,height,.038f},frame);
    for (int slat=0;slat<10;++slat) {
        const float y=(float(slat)+.5f)*height*.10f-height*.5f;
        a.cube(WeatheredMetal,p+V3{0,y,.094f},{width,.021f,.029f},colored(frame,.68f));
    }
}

} // namespace

const WorkshopExterior& workshopExterior(WorkshopBranch branch) {
    return layouts.at(unsigned(branch));
}

void workshopFrontage(Art& a,const GarageSite& site,const WorkshopExterior& design,bool detail) {
    const auto branch=site.workshopBranch();
    const float w=site.buildingHalfWidth(),d=site.buildingDepth(),h=design.eaves;
    const float opening=site.entranceHalfWidth();
    const auto trim=design.frame;
    const auto primary=workshopFloorPlan(branch).front();
    const float serviceSide=primary.aisle==BayAisle::Right?1.f:-1.f;
    if (!detail) {
        const bool pitched=design.roof.form!=RoofForm::Flat && design.roof.form!=RoofForm::Terrace;
        if (pitched) {
            // The common roof mesh is centered on its lot. Workshop coordinates start at the door.
            std::array<std::size_t,Count> begin{};
            for (unsigned finish=0;finish<Count;++finish) begin[finish]=a.bucket[finish].vertices.size();
            buildSlopedRoof(a,2.f*w,d,h,design.wall,design.coat,unsigned(branch)+18u,design.roof,false);
            for (unsigned finish=0;finish<Count;++finish)
                for (auto& vertex:std::span(a.bucket[finish].vertices).subspan(begin[finish])) vertex.p.z-=.5f*d;
        }
        const float fascia=branch==WorkshopBranch::FenCross?.72f:branch==WorkshopBranch::BeaconHill?.43f:.28f;
        const float roofEdge=branch==WorkshopBranch::Glasshouse?.55f:fascia;
        a.cube(design.trim,{0,h-roofEdge*.2f,.017f},{2.f*w-.02f,roofEdge,.24f},trim);
        a.cube(design.trim,{0,4.16f,design.canopy*.5f-.06f},
            {branch==WorkshopBranch::BeaconHill?2.f*w:2.f*opening+.74f,.22f,design.canopy},trim);
        if (branch==WorkshopBranch::Glasshouse) {
            // Observation suite projects over the opposite side of the service bay.
            const float suiteWidth=w*1.29f;
            const V3 suite{w*.25f,h+1.06f,-2.36f};
            a.cube(InteriorPlaster,suite,{suiteWidth,2.13f,4.60f},{.32f,.38f,.40f,1});
            a.cube(design.trim,suite+V3{0,1.10f,0},{suiteWidth+.25f,.23f,4.77f},trim);
            inspectionWindows(a,suite+V3{0,.04f,2.32f},suiteWidth-.22f,1.57f,7,trim,ArchitecturalGlass);
            for (float x:{suite.x-suiteWidth*.5f,suite.x+suiteWidth*.5f})
                a.beam(AnodizedTrim,{x,h-.1f,-.09f},{x,h+2.18f,-.09f},.12f,.18f,trim);
        } else if (branch==WorkshopBranch::WestMarsh) {
            a.cube(design.wall,{-w*.36f,h+.35f,-2.58f},{w*.92f,.72f,5.15f},design.coat);
            a.cube(design.trim,{-w*.36f,h+.76f,-2.58f},{w*.94f,.15f,5.26f},trim);
        } else if (branch==WorkshopBranch::FenCross) {
            for (float sign:{-1.f,1.f}) {
                a.cube(design.wall,{sign*w*.54f,h+.21f,-.18f},{w*.70f,.47f,.31f},design.coat);
                a.cube(design.trim,{sign*w*.54f,h+.46f,-.18f},{w*.72f,.10f,.42f},trim);
            }
        } else if (branch==WorkshopBranch::Canal || branch==WorkshopBranch::EastMill) {
            for (float sign:{-1.f,1.f}) extractor(a,{sign*w*.65f,h+.09f,-d*.67f},1.f,trim);
        } else if (branch==WorkshopBranch::Granary) {
            const V3 vent{w*.68f,h+.72f,-d*.76f};
            a.cyl(CorrugatedMetal,vent,{1.44f,1.54f,1.44f},trim);
            a.cyl(Galvanized,vent+V3{0,.82f,0},{1.64f,.16f,1.64f},trim);
        }
        return;
    }
    const auto badge=V3{0,std::clamp(h-.39f,4.50f,5.24f),.33f};
    const float board=std::min(w*1.14f,11.4f),cabinetHeight=h>5.35f?.69f:.55f;
    for (const float x:{-board*.31f,board*.31f})
        a.beam(WeatheredMetal,{x,std::min(h-.13f,badge.y),-.021f},{x,badge.y,.265f},.12f,.135f,trim);
    a.rounded(SignHousing,badge,{board,cabinetHeight,.18f},colored(trim,.69f));
    atlasSignFace(a,workshopMarqueeAtlas,unsigned(branch),CitySignType::Storefront,
        badge+V3{0,0,.107f},{0,0,1},board-.25f,cabinetHeight-.091f);
    const float frontY=std::min(h-1.11f,3.54f);
    const float sideX=(w+opening)*.5f;
    a.cube(design.trim,{serviceSide*sideX,frontY,.12f},{w-opening-.3f,.30f,.115f},trim);
    lettering(a,BacklitSign,design.service,{serviceSide*sideX,frontY,.190f},{1,0,0},{0,1,0},
        std::min(.034f,(w-opening-.52f)/(float(design.service.size())*6.f)),design.accent);
    const float reception=-serviceSide*(w-.83f);
    a.cube(SignHousing,{reception,2.40f,.031f},{1.36f,.19f,.065f},trim);
    lettering(a,White,"RECEPTION",{reception,2.40f,.068f},{1,0,0},{0,1,0},.020f,design.accent);
    const float lightZ=std::max(.36f,design.canopy-.24f);
    lightBox(a,{0,4.02f,lightZ},3.07f,trim);
    a.art.lights.push_back(stripLight({0,3.92f,lightZ},{0,-.96f,.28f},{1.43f,0,0},.081f,
        380.f,10.f,.49f,1.09f,gfx::lightColorTemperature(branch==WorkshopBranch::Glasshouse?4870.f:3390.f)));
    for (float side:{-1.f,1.f}) {
        const auto corner=V3{side*(w-.22f),2.63f,.143f};
        a.pipe(WeatheredMetal,std::array{corner+V3{0,h-2.37f,0},corner,corner+V3{0,-2.31f,.032f}},.041f,trim);
        const float x=side*sideX;
        for (const float z:{-d*.29f,-d*.63f}) {
            const float y=h-.96f;
            const float length=d*.188f;
            a.cube(Glass,{side*(w+.025f),y,z},{.055f,.53f,length},trim);
            for (float shift:{-.44f,0.f,.44f})
                a.cube(AnodizedTrim,{side*(w+.058f),y,z+shift*length},{.070f,.58f,.071f},trim);
        }
        if (branch==WorkshopBranch::Glasshouse || branch==WorkshopBranch::Northwood || branch==WorkshopBranch::Highridge) {
            for (unsigned fin=0;fin<4u;++fin) {
                const float f=rf::mix(opening+.29f,w-.28f,float(fin)/3.f);
                a.cube(design.trim,{side*f,(h+.32f)*.5f,.102f},{.083f,h-.32f,.11f},trim);
            }
        }
        if (branch==WorkshopBranch::VineFarm || branch==WorkshopBranch::Moorland) {
            const auto beamX=side*(opening+.45f);
            a.beam(Timber,{beamX,4.02f,.15f},{side*(w-.31f),h-.15f,.15f},.153f,.16f,trim);
            a.cube(RusticatedStone,{x,.29f,.046f},{w-opening-.2f,.57f,.14f},design.coat);
        }
    }
    if (branch==WorkshopBranch::Foundry) {
        for (float side:{-1.f,1.f}) {
            const float x=side*(w-.48f);
            a.beam(HonedConcrete,{x,.09f,.07f},{x,h+.19f,.07f},.72f,.39f,design.coat);
            a.cube(FoundryStone,{x,h+.20f,.08f},{.81f,.12f,.54f},design.coat);
        }
    } else if (branch==WorkshopBranch::BeaconHill || branch==WorkshopBranch::WestMarsh) {
        const float x=serviceSide*w*.72f;
        a.cube(design.trim,{x,1.51f,.08f},{1.73f,3.02f,.11f},trim);
        inspectionWindows(a,{x,1.87f,.154f},1.42f,1.49f,2,trim,SatinGlass);
    } else if (branch==WorkshopBranch::HollowEnd || branch==WorkshopBranch::Granary) {
        shopShutter(a,{serviceSide*sideX,1.71f,.083f},w-opening-.47f,3.06f,trim);
    } else if (branch==WorkshopBranch::SlateEnd) {
        const float x=sideX;
        for (float side:{-1.f,1.f}) {
            const auto end=[&](float t){return V3{side*x+1.12f*std::cos(t),2.34f+.93f*std::sin(t),.11f};};
            for (unsigned i=0;i<9u;++i)
                a.beam(FoundryStone,end(rf::pi*float(i)/9.f),end(rf::pi*float(i+1u)/9.f),.13f,.16f,design.coat);
        }
    }
}

} // namespace relay::scenery
