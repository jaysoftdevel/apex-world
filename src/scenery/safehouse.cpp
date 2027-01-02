#include "facilities.hpp"
#include "materials.hpp"
#include "service_detail.hpp"
#include "studio_lighting.hpp"

#include <frontier/platform.hpp>

namespace relay::scenery {
namespace {

constexpr float width=GarageSite::homeGarageHalfWidth;
constexpr float depth=GarageSite::homeGarageDepth;
constexpr float opening=GarageSite::homeGarageOpening;
constexpr float garageCeiling=3.12f;
constexpr float cottageX=GarageSite::cottageX,cottageZ=GarageSite::cottageZ;
constexpr float cottageSide=GarageSite::cottageHalfWidth,cottageEnd=GarageSite::cottageHalfDepth;
constexpr Color stone{.72f,.68f,.61f,1}, cedar{.59f,.42f,.29f,1};
constexpr Color steel{.31f,.37f,.37f,1}, teal{.48f,.84f,.72f,1};
constexpr Color siding{.66f,.80f,.82f,1},trim{.91f,.89f,.82f,1},slate{.55f,.61f,.67f,1};

void storageWall(Art& art,float z) {
    art.cube(InteriorOak,{0,1.52f,z},{12.7f,3.04f,.32f},cedar);
    for (float x=-6.1f;x<=6.1f;x+=.40f)
        art.cube(AnodizedTrim,{x,1.52f,z+.167f},{.021f,2.88f,.022f},steel);
    art.cube(SignHousing,{0,2.41f,z+.194f},{4.24f,.56f,.085f},steel);
    lettering(art,NeutralDiffuser,"MOORLAND GARAGE",{0,2.41f,z+.245f},{1,0,0},{0,1,0},.030f,teal);
    for (const float x:{-4.9f,4.9f}) {
        art.rounded(Charcoal,{x,.47f,z+.47f},{2.5f,.94f,.7f},steel);
        art.cube(InteriorOak,{x,.98f,z+.49f},{2.56f,.095f,.75f},cedar);
        for (const float offset:{-.81f,0.f,.81f})
            art.cube(AnodizedTrim,{x+offset,.63f,z+.832f},{.28f,.032f,.037f},teal);
    }
}

void gable(Art& art,V3 center,float halfWidth,float halfDepth,float rise,Finish endFinish,Color endColor) {
    const auto at=[&](float x,float y,float z){ return center+V3{x,y,z}; };
    for (const float side:{-1.f,1.f}) {
        const float edge=side*(halfWidth+.28f),extent=halfDepth+.28f;
        art.bucket[RoofTile].quad(at(edge,-.12f,-extent),at(edge,-.12f,extent),at(0,rise,extent),
            at(0,rise,-extent),slate,{0,1,0});
        art.beam(WeatheredMetal,at(edge,-.18f,-extent),at(edge,-.18f,extent),.14f,.14f,steel);
        art.bucket[endFinish].triangle(at(-halfWidth,0,side*halfDepth),at(halfWidth,0,side*halfDepth),
            at(0,rise,side*halfDepth),endColor,{0,0,side});
        for (const float across:{-1.f,1.f})
            art.beam(Timber,at(across*(halfWidth+.23f),-.10f,side*extent),at(0,rise,side*extent),.125f,.14f,trim);
    }
    art.beam(RoofTile,at(0,rise,-halfDepth-.29f),at(0,rise,halfDepth+.29f),.18f,.094f,slate);
}

void cottageWindow(Art& art,V3 center,float width,float height,float yaw,bool lit) {
    const auto at=[&](V3 p){ return center+rf::rotate(p,yaw); };
    art.cube(Timber,center,{width+.23f,height+.21f,.16f},trim,yaw);
    art.cube(lit?WarmWindow:SpandrelGlass,at({0,0,.088f}),{width,height,.024f},
        lit?Color{.70f,.57f,.43f,1}:Color{.64f,.75f,.79f,1},yaw);
    for (float x:{-.5f,0.f,.5f})
        art.cube(Timber,at({x*width,0,.111f}),{.059f,height+.045f,.058f},trim,yaw);
    art.cube(Timber,at({0,0,.115f}),{width,.051f,.058f},trim,yaw);
    art.cube(FoundryStone,at({0,-height*.5f-.09f,.082f}),{width+.27f,.10f,.26f},stone,yaw);
}

void homeEntrance(Art& art,float front,float sill) {
    // Match the porch and its door hardware to the cottage sill on sloped lots.
    const auto at=[&](float x,float y,float z){return V3{cottageX+x,sill+y,front+z};};
    art.cube(Timber,at(0,1.54f,.176f),{.69f,.715f,.049f},trim);
    art.cube(WarmWindow,at(0,1.54f,.204f),{.60f,.62f,.019f},{.80f,.68f,.53f,1});
    art.cube(Timber,at(0,1.54f,.219f),{.031f,.65f,.033f},trim);
    art.cube(Timber,at(0,1.54f,.219f),{.63f,.033f,.03f},trim);
    art.cube(AnodizedTrim,at(0,.935f,.182f),{.37f,.101f,.049f},steel);
    art.cube(Charcoal,at(0,.929f,.209f),{.31f,.031f,.019f});
    art.cube(AnodizedTrim,at(.655f,1.27f,.043f),{.085f,.168f,.09f},steel);
    art.cube(WarmDiffuser,at(.655f,1.27f,.087f),{.044f,.054f,.026f});
    art.cube(Timber,at(0,2.29f,1.18f),{3.12f,.187f,.18f},cedar);
    art.cube(Timber,at(0,2.45f,1.503f),{3.49f,.12f,.064f},trim);
    for (float side:{-1.f,1.f}) {
        art.cube(Timber,at(side*.177f,.47f,.176f),{.303f,.622f,.044f},trim);
        art.cube(Siding,at(side*.177f,.47f,.196f),{.253f,.565f,.027f},{.43f,.57f,.48f,1});
        const float x=side*1.42f;
        art.cube(FoundryStone,at(x,.195f,1.18f),{.327f,.375f,.34f},stone);
        art.cube(Timber,at(x,.414f,1.18f),{.35f,.078f,.36f},cedar);
        art.cube(Timber,at(x,2.121f,1.18f),{.295f,.11f,.29f},cedar);
        art.beam(Timber,at(x,1.68f,1.18f),at(x-side*.57f,2.24f,1.18f),.123f,.13f,cedar);
        art.beam(Timber,at(x,1.68f,1.18f),at(x,2.39f,.48f),.105f,.122f,cedar);
    }
    art.cube(SignHousing,at(-.895f,1.64f,.051f),{.49f,.328f,.117f},steel);
    lettering(art,White,"48",at(-.895f,1.64f,.115f),{1,0,0},{0,1,0},.030f,trim);
    for (float y:{1.973f,2.227f})
        art.cube(WeatheredMetal,at(.74f,y,.132f),{.23f,.053f,.208f},steel);
}

void garageEntrance(Art& art) {
    service_detail::entryPanel(art,{opening+.40f,1.26f,0},steel);
    service_detail::camera(art,{-opening-.42f,2.33f,0},steel);
    // Gable vent, tool-room vents, jamb seals and traditional coach lights.
    art.cube(Timber,{0,3.636f,.049f},{1.03f,.641f,.105f},trim);
    art.cube(Charcoal,{0,3.636f,.11f},{.908f,.524f,.044f});
    for (int i=-2;i<=2;++i)
        art.cube(Timber,{0,3.636f+.099f*float(i),.145f},{.949f,.055f,.066f},cedar);
    art.cube(PressedSteel,{0,2.577f,.069f},{2.f*opening+.32f,.068f,.174f},steel);
    art.cube(Timber,{0,2.907f,.04f},{2.f*width-.04f,.16f,.13f},trim);
    for (float side:{-1.f,1.f}) {
        const float jamb=side*(opening+.065f),light=side*(opening+.78f);
        art.cube(Rubber,{jamb,1.301f,.16f},{.076f,2.46f,.03f});
        for (float y:{.25f,1.23f,2.35f})
            art.cube(AnodizedTrim,{jamb,y,.18f},{.117f,.084f,.032f},trim);
        art.cube(WeatheredMetal,{light,1.89f,.064f},{.144f,.366f,.158f},steel);
        art.cube(WarmDiffuser,{light,1.89f,.186f},{.177f,.293f,.135f},{.91f,.74f,.52f,1});
        for (float y:{1.73f,2.05f})
            art.cube(PressedSteel,{light,y,.17f},{.242f,.053f,.235f},steel);
        for (float offset:{-.078f,.078f})
            art.cube(AnodizedTrim,{light+offset,1.89f,.254f},{.022f,.29f,.026f},steel);
        service_detail::intake(art,side,{side*width,2.01f,-depth*.70f},1.42f,steel);
    }
}

}

void safehouseExterior(Art& art,const CityLayout& city,const GarageSite& site,bool detail) {
    const auto cottage=site.at(cottageX,cottageZ);
    const float ground=city.elevation(cottage.x,cottage.z)-site.door.y;
    const float sill=ground+.29f,eaves=sill+2.86f,front=cottageZ+cottageEnd,rear=cottageZ-cottageEnd;
    const auto surface=[&](Finish finish,float left,float right,float frontEdge,float rearEdge,float lift,Color color) {
        const auto at=[&](float x,float z) {
            const auto corner=site.at(x,z);
            return V3{x,city.elevation(corner.x,corner.z)-site.door.y+lift,z};
        };
        art.bucket[finish].quad(at(left,frontEdge),at(right,frontEdge),at(right,rearEdge),at(left,rearEdge),color,{0,1,0});
    };
    if (detail) {
        homeEntrance(art,front,sill);
        garageEntrance(art);
        const float benchZ=-depth+.80f;
        art.rounded(WeatheredMetal,{-1.58f,.46f,benchZ},{2.36f,.91f,.69f},steel);
        art.cube(InteriorOak,{-1.58f,.96f,benchZ},{2.51f,.11f,.77f},cedar);
        art.cube(InteriorStock,{-1.58f,1.63f,benchZ-.31f},{2.42f,1.14f,.060f},cedar);
        art.rounded(WeatheredMetal,{-2.15f,1.13f,benchZ+.02f},{.58f,.26f,.37f},{.54f,.23f,.16f,1});
        for (unsigned handle=0;handle<7;++handle) {
            const float x=-2.51f+.29f*float(handle);
            const float length=.24f+.08f*float(handle%3u);
            art.cube(AnodizedTrim,{x,1.42f+.04f*float(handle%2u),benchZ-.25f},{.063f,length,.052f},steel);
            art.cube(WeatheredMetal,{x,1.55f+.05f*float(handle%3u),benchZ-.23f},{.116f,.074f,.088f});
        }
        for (unsigned shelf=0;shelf<2;++shelf) {
            const float height=1.05f+.62f*float(shelf);
            art.cube(Timber,{2.97f,height,-8.60f},{.54f,.064f,2.20f},cedar);
            for (float z:{-9.36f,-8.60f,-7.84f})
                art.cube(InteriorStock,{2.97f,height+.19f,z},{.39f,.34f,.45f},colored(stone,.83f+.08f*float(shelf)));
        }
        for (float x:{cottageX-cottageSide+.18f,cottageX+cottageSide-.18f}) {
            art.beam(Galvanized,{x,eaves-.08f,front+.10f},{x,sill-.09f,front+.10f},.073f,.085f,steel);
            art.beam(Galvanized,{x,sill-.09f,front+.10f},{x,sill-.20f,front+.35f},.081f,.085f,steel);
        }
        for (const float side:{-1.f,1.f}) {
            const float edge=side*(cottageSide+.05f)+cottageX;
            art.cube(Timber,{edge,sill+1.40f,front+.06f},{.16f,2.82f,.15f},trim);
            for (float z:{front+1.08f,front+1.84f}) {
                const float x=cottageX+side*2.35f;
                const auto p=site.at(x,z);
                const float y=city.elevation(p.x,p.z)-site.door.y;
                art.cube(Timber,{x,y+.30f,z},{.78f,.28f,.50f},cedar);
                art.bucket[HedgeLeaves].add(art.crown,rf::compose({x,y+.59f,z},{},{.64f,.54f,.37f}),
                    {.50f,.63f,.44f,1});
            }
        }
        for (const float z:{-2.20f,-6.10f,-9.60f}) {
            art.cube(PressedSteel,{0,garageCeiling-.25f,z},{4.58f,.13f,.29f},steel);
            art.cube(NeutralDiffuser,{0,garageCeiling-.33f,z},{4.42f,.037f,.21f});
        }
        const auto mailboxGround=site.at(cottageX+1.37f,site.apron-.24f);
        const float mailboxY=city.elevation(mailboxGround.x,mailboxGround.z)-site.door.y;
        art.cube(Timber,{cottageX+1.37f,mailboxY+.49f,site.apron-.24f},{.12f,.98f,.13f},cedar);
        art.rounded(WeatheredMetal,{cottageX+1.37f,mailboxY+1.03f,site.apron-.24f},{.47f,.31f,.40f},steel);
        lettering(art,White,"48",{cottageX+1.37f,mailboxY+1.03f,site.apron-.029f},{1,0,0},{0,1,0},.017f,trim);
        return;
    }
    const auto solid=[&](Finish finish,V3 center,V3 size,Color color) {
        art.cube(finish,center,size,color);
        art.obstacle(center,size);
    };
    surface(Cement,-width,width,0.f,-depth,.035f,{.59f,.61f,.60f,1});
    for (unsigned section=0;section<9;++section) {
        const float span=site.apron/9.f;
        surface(BoardConcrete,-opening-.3f,opening+.3f,span*float(section+1u),span*float(section),.033f,stone);
    }
    for (const float side:{-1.f,1.f}) {
        const float widthAtDoor=width-opening;
        solid(CreamBrick,{side*(opening+widthAtDoor*.5f),1.43f,-.17f},
            {widthAtDoor,2.86f,.34f},stone);
        solid(BoardConcrete,{side*(width-.16f),1.44f,-depth*.5f},
            {.32f,3.37f,depth},stone);
        art.cube(PressedSteel,{side*(opening+.047f),1.29f,.043f},{.091f,2.62f,.22f},steel);
        const float x=side*2.10f;
        surface(RoadPaint,x-.045f,x+.045f,-4.40f,-10.65f,.044f,teal);
    }
    surface(RoadPaint,-2.10f,2.10f,-10.56f,-10.65f,.044f,teal);
    solid(BoardConcrete,{0,1.44f,-depth+.16f},{width*2.f,3.37f,.32f},stone);
    solid(CreamBrick,{0,2.83f,-.17f},{width*2.f,.58f,.34f},stone);
    solid(InteriorOak,{0,garageCeiling,-depth*.5f},{width*2.f,.17f,depth},cedar);
    gable(art,{0,garageCeiling,-depth*.5f},width,depth*.5f,1.42f,CreamBrick,stone);
    art.cube(WarmDiffuser,{0,2.68f,.14f},{.91f,.078f,.16f});
    art.art.lights.push_back(stripLight({0,2.66f,.16f},{0,-1,.24f},{.44f,0,0},.05f,
        320.f,8.5f,.42f,1.06f,gfx::lightColorTemperature(3300.f)));
    art.art.lights.push_back(stripLight({0,2.80f,-6.40f},{0,-1,0},{1.78f,0,0},.08f,
        830.f,9.5f,.43f,1.09f,gfx::lightColorTemperature(4100.f)));

    const V3 houseSize{2.f*cottageSide,2.86f,2.f*cottageEnd};
    solid(BoardConcrete,{cottageX,sill-.55f,cottageZ},{houseSize.x+.035f,1.10f,houseSize.z+.035f},stone);
    solid(Siding,{cottageX,sill+houseSize.y*.5f,cottageZ},houseSize,siding);
    gable(art,{cottageX,eaves,cottageZ},cottageSide,cottageEnd,1.72f,Siding,siding);
    art.cube(RedBrick,{cottageX+2.18f,eaves+1.23f,cottageZ-1.09f},{.53f,2.32f,.60f},{.70f,.52f,.42f,1});
    art.cube(FoundryStone,{cottageX+2.18f,eaves+2.39f,cottageZ-1.09f},{.66f,.12f,.73f},stone);
    for (float x:{cottageX-2.39f,cottageX+2.39f})
        cottageWindow(art,{x,sill+1.48f,front+.028f},1.53f,1.15f,0.f,x>cottageX);
    cottageWindow(art,{cottageX,sill+1.55f,rear-.025f},1.77f,1.20f,rf::pi,false);
    for (float side:{-1.f,1.f}) {
        cottageWindow(art,{cottageX+side*(cottageSide+.025f),sill+1.52f,cottageZ+1.51f},1.24f,1.14f,
            side*rf::pi*.5f,side>0.f);
        cottageWindow(art,{cottageX+side*(cottageSide+.025f),sill+1.72f,cottageZ-2.61f},.92f,.77f,
            side*rf::pi*.5f,false);
    }
    cottageWindow(art,{cottageX,eaves+.48f,front+.028f},.74f,.59f,0.f,false);
    art.cube(Timber,{cottageX,sill+1.06f,front+.067f},{1.06f,2.15f,.12f},trim);
    art.cube(Siding,{cottageX,sill+1.06f,front+.131f},{.88f,2.05f,.064f},{.43f,.57f,.48f,1});
    art.cube(AnodizedTrim,{cottageX+.32f,sill+.98f,front+.175f},{.11f,.061f,.081f},steel);
    // Give the full porch a footing, including the downhill edge.
    float footing=ground-.16f;
    for (float dx:{-1.645f,0.f,1.645f}) for (float dz:{0.f,.67f,1.37f}) {
        const auto corner=site.at(cottageX+dx,front+dz);
        footing=std::min(footing,art.pavingGrid.elevation(city,corner)-site.door.y-.15f);
    }
    const float porchTop=sill+.01f;
    art.cube(CreamBrick,{cottageX,(porchTop+footing)*.5f,front+.63f},{3.29f,porchTop-footing,1.48f},stone);
    for (const float offset:{-1.42f,1.42f})
        art.cube(Timber,{cottageX+offset,sill+1.18f,front+1.18f},{.17f,2.39f,.17f},trim);
    art.cube(RoofTile,{cottageX,sill+2.46f,front+.67f},{3.47f,.16f,1.66f},slate);
    art.cube(WarmDiffuser,{cottageX+.74f,sill+2.10f,front+.145f},{.16f,.21f,.13f});
    art.art.lights.push_back(stripLight({cottageX+.74f,sill+2.05f,front+.18f},{0,-1,.37f},{.07f,0,0},.05f,
        185.f,5.8f,.39f,.99f,gfx::lightColorTemperature(3000.f)));
    const float backBoundary=-GarageSite::homeLotDepth+.06f;
    const auto lawnTint=Color{.86f,.91f,.80f,1.f};
    for (const float side:{-1.f,1.f}) {
        const float left=cottageX+std::min(.96f*side,3.8f*side),right=cottageX+std::max(.96f*side,3.8f*side);
        const float frontBoundary=std::min(front+4.0f,site.apron-.50f);
        if (frontBoundary>front+.27f)
            surface(Lawn,left,right,frontBoundary,front+.18f,.029f,lawnTint);
        surface(Lawn,left,right,rear-.07f,backBoundary,.029f,lawnTint);
    }
    surface(YardPavers,cottageX-1.08f,cottageX+1.08f,rear-.06f,backBoundary,.041f,stone);
    for (const float x:{cottageX-2.52f,cottageX+2.52f}) {
        const float z=(rear+backBoundary)*.5f;
        const auto at=site.at(x,z);
        const float floor=city.elevation(at.x,at.z)-site.door.y;
        art.cube(YardCedar,{x,floor+.22f,z},{1.78f,.40f,.60f},cedar);
        art.cube(YardMulch,{x,floor+.43f,z},{1.63f,.016f,.48f});
        for (const float offset:{-.47f,.03f,.50f})
            art.bucket[HedgeLeaves].add(art.crown,rf::compose({x+offset,floor+.57f,z},{},{.41f,.34f,.39f}),
                {.62f,.72f,.48f,1.f});
    }
}

WorldArt buildSafehouseShowroom(gfx::Renderer& renderer) {
    Art art(renderer,teal);
    workshopMaterials(art,rf::executableDirectory()/"assets"/"glassport",true);
    auto& e=art.art.environment;
    e=lighting();
    e.atmosphere.enabled=false;
    e.fogDensity=0.f;
    e.sunDirection={-.55f,.81f,.20f};
    e.sunIntensity=.48f;
    e.shadowDistance=24.f;
    e.skyColor={.25f,.31f,.34f,1};
    e.ambientIntensity=.77f;
    e.imageLightingWeight=.9f;
    e.imageBackgroundWeight=0.f;
    const std::array panels{
        StudioPanel{{-2.85f,4.64f,0},.37f,3.28f,4730.f,515.f,3.05f,NeutralDiffuser},
        StudioPanel{{2.85f,4.64f,0},.37f,3.28f,4950.f,528.f,3.15f,NeutralDiffuser},
        StudioPanel{{0,4.55f,-5.64f},2.4f,.42f,3660.f,414.f,2.36f,WarmDiffuser},
    };
    installStudioLights(art,panels,{0,.75f,0},{.19f,.22f,.23f,1});
    art.art.probes.push_back({579u,{0,2.25f,0},{24.f,10.f,24.f},0,157,2.5f});
    art.finish[Cement].clearcoat=.23f;
    art.finish[Cement].clearcoatRoughness=.31f;
    art.cube(Cement,{0,-.20f,0},{28.5f,.35f,29.f},{.57f,.60f,.59f,1});
    art.cube(InteriorAcoustic,{0,8.35f,0},{28.5f,.20f,29.f},steel);
    art.cube(InteriorPlaster,{0,4.14f,-14.10f},{28.5f,8.28f,.32f},stone);
    art.cube(InteriorPlaster,{0,4.14f,14.10f},{28.5f,8.28f,.32f},stone);
    for (const auto& panel:panels) {
        for (const float side:{-1.f,1.f}) {
            const auto eye=panel.position+V3{0,.098f,side*panel.halfLength*.72f};
            art.beam(Steel,eye,{eye.x,8.27f,eye.z},.025f,.025f,steel);
        }
    }
    for (const float side:{-1.f,1.f}) {
        art.cube(InteriorPlaster,{side*14.10f,4.14f,0},{.32f,8.28f,28.5f},stone);
        art.cube(AnodizedTrim,{side*2.56f,-.019f,0},{.040f,.016f,7.12f},teal);
        for (const float z:{-6.40f,-2.85f,.70f,4.25f}) {
            const float x=side*13.85f;
            art.cube(InteriorOak,{x,1.7f,z},{.17f,3.40f,2.76f},cedar);
            art.cube(WarmDiffuser,{x-side*.105f,1.62f,z},{.024f,2.0f,.060f});
        }
    }
    storageWall(art,-13.68f);
    art.flush();
    art.art.indexBatches();
    return std::move(art.art);
}

} // namespace relay::scenery
