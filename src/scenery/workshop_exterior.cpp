#include "workshop_exterior.hpp"
#include "roads.hpp"
#include "service_detail.hpp"
#include "workshop_interiors.hpp"
#include "workshop_lighting.hpp"

namespace relay::scenery {
namespace {

constexpr float doorHeight=3.83f;

void workshopEntrance(Art& a,const GarageSite& site,const WorkshopExterior& design,float receptionSide) {
    const float w=site.buildingHalfWidth(),d=site.buildingDepth(),opening=site.entranceHalfWidth();
    const auto trim=design.frame;
    // The roller barrel is boxed in above the clear opening. Guide channels,
    // photocells and marked impact guards occupy only the fixed jambs.
    a.cube(Galvanized,{0,doorHeight+.101f,.20f},{2.f*opening+.32f,.187f,.192f},trim);
    a.cube(Charcoal,{0,doorHeight+.052f,.298f},{2.f*opening-.045f,.043f,.018f});
    for (float side:{-1.f,1.f}) {
        const float x=side*(opening+.092f);
        a.cube(PressedSteel,{x,doorHeight*.5f,.14f},{.16f,doorHeight,.053f},trim);
        a.cube(Charcoal,{x,1.96f,.176f},{.093f,3.72f,.027f});
        a.cube(NeutralDiffuser,{x,2.77f,.195f},{.045f,.89f,.024f},design.accent);
        a.cube(Galvanized,{x,.736f,.186f},{.171f,1.21f,.057f},trim);
        for (int band=0;band<5;++band) {
            const float y=.237f+.215f*float(band);
            const V3 left{x-.08f,y-.046f*side,.217f},right{x+.08f,y+.046f*side,.217f};
            const V3 rise{0,.098f,0};
            a.bucket[SignYellow].quad(left,right,right+rise,left+rise,{1,1,1,1},{0,0,1});
        }
        a.cube(Charcoal,{x,.37f,.238f},{.129f,.126f,.063f});
        a.cube(CoolDiffuser,{x,.37f,.272f},{.056f,.041f,.013f},{.34f,.78f,.59f,1});
        const float edge=side*(opening+.267f);
        a.beam(AnodizedTrim,{edge,3.78f,.028f},{edge,4.07f,design.canopy-.17f},.081f,.077f,trim);
        // Keep the new vents below the clerestory and the riser between its lights.
        service_detail::intake(a,side,{side*w,2.16f,-d*.29f},d*.16f,trim);
        service_detail::intake(a,side,{side*w,2.16f,-d*.63f},d*.16f,trim);
    }
    service_detail::serviceBox(a,-receptionSide,{-receptionSide*w,1.42f,-d*.46f},design.eaves,trim);
    service_detail::camera(a,{-receptionSide*(opening+.101f),3.49f,.165f},trim);
    service_detail::entryPanel(a,{receptionSide*(opening+.135f),1.59f,.166f},trim);

    const float entry=receptionSide*(w-.83f);
    a.cube(AnodizedTrim,{entry,.216f,.032f},{1.17f,.245f,.052f},{.68f,.70f,.69f,1});
    a.cube(PressedSteel,{entry-receptionSide*.39f,1.045f,.025f},{.097f,.215f,.048f},trim);
    for (float y:{1.23f,1.30f})
        a.cube(White,{entry,y,.016f},{1.22f,.029f,.013f},design.accent);
    a.cube(Charcoal,{entry,2.121f,.031f},{.37f,.079f,.067f});
    a.beam(AnodizedTrim,{entry,2.12f,.064f},{entry+receptionSide*.22f,2.23f,.078f},.026f,.034f,trim);
}

template<class GroundPoint>
void workshopEquipment(Art& a,const GarageSite& site,const WorkshopExterior& design,const GroundPoint& point) {
    const auto floor=workshopFloor(site);
    const float doorToStall=rf::dot(site.door-site.stall(),site.outward);
    const auto layout=placeWorkshopBays(floor,workshopFloorPlan(site.workshopBranch()));
    for (auto bay:layout.active()) {
        bay.center=point(bay.center.x,bay.center.z-doorToStall,.037f);
        installWorkshopBay(a,bay,design.accent,true);
    }
    const float w=site.buildingHalfWidth(),d=site.buildingDepth();
    const auto trim=design.frame;
    for (float side:{-1.f,1.f}) {
        const auto post=point(side*(site.entranceHalfWidth()+.18f),.46f,0.f);
        a.cyl(WeatheredMetal,post+V3{0,.54f,0},{.22f,1.08f,.22f},design.accent);
        a.cyl(Charcoal,post+V3{0,.81f,0},{.224f,.13f,.224f},trim);
        a.obstacle(post+V3{0,.54f,0},{.23f,1.08f,.23f});
        const auto fuse=V3{side*(w-.24f),1.50f,-d*.47f};
        a.cube(CastIron,fuse,{.11f,.59f,.42f},trim);
        a.pipe(Galvanized,std::array{fuse,fuse+V3{0,design.eaves-1.91f,0},fuse+V3{0,design.eaves-1.91f,-d*.36f}},.026f,trim);
    }
}

} // namespace

void driveInWorkshop(Art& a,const CityLayout& city,const GarageSite& site,bool detail) {
    const auto& design=workshopExterior(site.workshopBranch());
    const float w=site.buildingHalfWidth(),d=site.buildingDepth(),opening=site.entranceHalfWidth();
    const float h=design.eaves;
    const auto point=[&](float x,float z,float lift) {
        const auto p=site.at(x,z);
        return V3{x,city.elevation(p.x,p.z)-site.door.y+lift,z};
    };
    auto plan=workshopLayout(site);
    plan.floors=design.offices;
    plan.wall=design.wall;
    plan.cladding=design.trim;
    plan.masonry=design.coat;
    plan.trim=design.frame;
    plan.accent=design.accent;
    const float officeWidth=std::min(plan.officeWidth,w*1.52f);
    const float officeDepth=std::min(plan.officeDepth,d*.47f);
    const V3 offices{plan.officeOffset,h+.153f,-d+officeDepth*.58f};
    const auto room=site.kind==Facility::BodyWorks?WorkshopRoom::Body:
        site.kind==Facility::Repair?WorkshopRoom::Repair:WorkshopRoom::Performance;
    const float receptionSide=workshopFloorPlan(site.workshopBranch()).front().aisle==BayAisle::Right?-1.f:1.f;
    workshopFrontage(a,site,design,detail);
    if (detail) {
        workshopEquipment(a,site,design,point);
        workshopEntrance(a,site,design,receptionSide);
        if (plan.floors) workshopOfficeFloors(a,plan,room,offices,officeWidth,officeDepth,false,true);
        return;
    }
    const auto slab=[&](Finish finish,float left,float right,float start,float end,float lift,Color color) {
        a.bucket[finish].quad(point(left,start,lift),point(right,start,lift),point(right,end,lift),
            point(left,end,lift),color,{0,1,0});
    };
    slab(Cement,-w,w,-d,.015f,.033f,{.67f,.69f,.68f,1});
    for (int row=0;row<8;++row) {
        const float step=site.apron/8.f;
        slab(FoundryPaving,-opening-.32f,opening+.32f,float(row)*step,float(row+1)*step,.030f,{.77f,.76f,.72f,1});
    }
    const auto solid=[&](Finish finish,V3 center,V3 size,Color color) {
        a.cube(finish,center,size,color);
        a.obstacle(center,size);
    };
    solid(design.wall,{0,(h-.25f)*.5f,-d+.22f},{2.f*w,h+.25f,.44f},design.coat);
    for (float side:{-1.f,1.f}) {
        const float wallX=side*(w-.19f);
        solid(design.wall,{wallX,(h-.25f)*.5f,-d*.50f},{.38f,h+.25f,d},design.coat);
        const float wingWidth=w-opening;
        const bool reception=side==receptionSide;
        const float ext=wingWidth-(reception?1.66f:0.f),x=side*(opening+ext*.5f);
        const auto closed=site.workshopBranch()==WorkshopBranch::HollowEnd || site.workshopBranch()==WorkshopBranch::Granary;
        const float windowWidth=ext-(design.windowBays>=3?.39f:.81f);
        const float windowHeight=std::min(design.windowHeight,doorHeight-.90f);
        const float windowFloor=std::max(.45f,2.38f-windowHeight*.64f);
        const float windowTop=windowFloor+windowHeight;
        const auto frontPiece=[&](float center,float y,float width,float height) {
            a.cube(design.wall,{center,y,-.217f},{width,height,.434f},design.coat);
        };
        a.obstacle({side*(opening+wingWidth*.5f),(doorHeight-.25f)*.5f,-.217f},
            {wingWidth,doorHeight+.25f,.434f});
        if (!reception && closed) frontPiece(x,(doorHeight-.25f)*.5f,ext,doorHeight+.25f);
        else {
            frontPiece(x,(windowFloor-.25f)*.5f,ext,windowFloor+.25f);
            frontPiece(x,(windowTop+doorHeight)*.5f,ext,doorHeight-windowTop);
            const float shoulder=(ext-windowWidth)*.50f;
            for (float edge:{-1.f,1.f})
                frontPiece(x+edge*(ext-shoulder)*.5f,(windowTop+windowFloor)*.5f,shoulder,windowHeight);
            const auto glass=site.kind==Facility::BodyWorks?SatinGlass:DisplayGlass;
            const float pitch=windowWidth/float(design.windowBays);
            for (unsigned pane=0;pane<design.windowBays;++pane) {
                const float paneX=x-windowWidth*.5f+(float(pane)+.5f)*pitch;
                a.cube(glass,{paneX,windowFloor+windowHeight*.5f,-.06f},{pitch-.046f,windowHeight,.041f},
                    { .72f,.81f,.82f,1 });
                a.cube(AnodizedTrim,{paneX+pitch*.5f,windowFloor+windowHeight*.5f,-.022f},
                    {.069f,windowHeight+.11f,.14f},design.frame);
            }
            for (float y:{windowFloor-.044f,windowTop+.031f})
                a.cube(design.trim,{x,y,.011f},{windowWidth+.139f,.096f,.19f},design.frame);
        }
        if (reception) {
            const float entry=side*(w-.83f);
            frontPiece(entry,(2.43f+doorHeight)*.5f,1.66f,doorHeight-2.43f);
            a.cube(design.trim,{entry,1.21f,-.088f},{1.66f,2.44f,.14f},design.frame);
            const float face=-.012f;
            a.cube(SatinGlass,{entry,1.37f,face},{1.23f,1.62f,.034f},{.67f,.83f,.83f,1});
            a.cube(design.trim,{entry,.228f,face},{1.23f,.43f,.045f},design.frame);
            for (const float edge:{-1.f,1.f})
                a.cube(AnodizedTrim,{entry+.646f*edge,1.206f,.023f},{.059f,2.18f,.084f},design.frame);
            a.cube(Steel,{entry-side*.39f,1.04f,.061f},{.128f,.029f,.054f},design.accent);
            a.cube(design.trim,{entry,2.56f,.265f},{1.57f,.155f,.59f},design.frame);
            a.cube(WarmDiffuser,{entry,2.470f,.317f},{1.16f,.028f,.155f},{.82f,.91f,.86f,1});
        }
        a.cube(Steel,{side*(opening+.052f),doorHeight*.50f,.014f},{.107f,doorHeight,.23f},design.frame);
        for (float z:{-10.22f,-8.51f,-6.80f,-5.09f}) {
            const float edge=side*2.50f;
            slab(RoadPaint,edge-.054f,edge+.054f,z,std::min(z+1.21f,-4.55f),paintLift,design.accent);
        }
    }
    solid(design.wall,{0,(h+doorHeight)*.5f,-.217f},{2.f*w,h-doorHeight,.434f},design.coat);
    solid(StandingSeamRoof,{0,h,-d*.5f},{2.f*w,.26f,d},design.frame);
    if (plan.floors) workshopOfficeFloors(a,plan,room,offices,officeWidth,officeDepth,false,false);
    a.cube(Steel,{0,doorHeight+.087f,.053f},{2.f*opening+.235f,.178f,.206f},design.frame);
    slab(RoadPaint,-2.505f,2.505f,-10.65f,-10.54f,paintLift,design.accent);
    slab(RoadPaint,-2.505f,2.505f,-4.55f,-4.44f,paintLift,design.accent);
    for (float row:{.21f,.47f,.72f}) {
        const float z=-d*row,y=h-.30f;
        a.beam(WeatheredMetal,{-w,y,z},{w,y,z},.18f,.22f,design.frame);
    }
    const auto branch=site.workshopBranch();
    const bool paint=branch==WorkshopBranch::Canal || branch==WorkshopBranch::FenCross;
    const float kelvin=paint?5450.f:site.kind==Facility::Repair?4050.f:4870.f;
    const auto panels=workshopCeiling(a,paint?WorkshopRoom::Paint:room,unsigned(branch),{0,h-.76f,-d*.48f},kelvin);
    installStudioFixtures(a,panels);
}

} // namespace relay::scenery
