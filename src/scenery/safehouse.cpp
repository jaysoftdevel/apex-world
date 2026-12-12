#include "facilities.hpp"
#include "materials.hpp"
#include "studio_lighting.hpp"

#include <frontier/platform.hpp>

namespace relay::scenery {
namespace {

constexpr float width=GarageSite::halfWidth;
constexpr float depth=GarageSite::depth;
constexpr float opening=GarageSite::doorHalfWidth;
constexpr float garageCeiling=4.08f;
constexpr Color stone{.72f,.68f,.61f,1}, cedar{.59f,.42f,.29f,1};
constexpr Color steel{.31f,.37f,.37f,1}, teal{.48f,.84f,.72f,1};

void storageWall(Art& art,float z) {
    art.cube(InteriorOak,{0,1.52f,z},{12.7f,3.04f,.32f},cedar);
    for (float x=-6.1f;x<=6.1f;x+=.40f)
        art.cube(AnodizedTrim,{x,1.52f,z+.167f},{.021f,2.88f,.022f},steel);
    art.cube(SignHousing,{0,2.41f,z+.194f},{4.24f,.56f,.085f},steel);
    lettering(art,NeutralDiffuser,"WESTBANK GARAGE",{0,2.41f,z+.245f},{1,0,0},{0,1,0},.030f,teal);
    for (const float x:{-4.9f,4.9f}) {
        art.rounded(Charcoal,{x,.47f,z+.47f},{2.5f,.94f,.7f},steel);
        art.cube(InteriorOak,{x,.98f,z+.49f},{2.56f,.095f,.75f},cedar);
        for (const float offset:{-.81f,0.f,.81f})
            art.cube(AnodizedTrim,{x+offset,.63f,z+.832f},{.28f,.032f,.037f},teal);
    }
}

}

void safehouseExterior(Art& art,const CityLayout& city,const GarageSite& site,bool detail) {
    if (detail) {
        storageWall(art,-depth+.52f);
        for (const float side:{-1.f,1.f}) {
            const float edge=side*(opening+.28f);
            art.cyl(WeatheredMetal,{edge,.49f,.69f},{.18f,.98f,.18f},steel);
            art.cyl(NeutralDiffuser,{edge,.86f,.69f},{.19f,.065f,.19f},teal);
            art.obstacle({edge,.49f,.69f},{.19f,.98f,.19f});
        }
        for (const float z:{-3.48f,-8.22f,-13.1f}) {
            art.cube(PressedSteel,{0,garageCeiling-.25f,z},{4.58f,.13f,.29f},steel);
            art.cube(NeutralDiffuser,{0,garageCeiling-.33f,z},{4.42f,.037f,.21f});
        }
        for (float x=-7.76f;x<7.8f;x+=.40f)
            art.cube(Timber,{x,5.63f,-1.34f},{.057f,2.88f,.15f},cedar);
        return;
    }
    const auto solid=[&](Finish finish,V3 center,V3 size,Color color) {
        art.cube(finish,center,size,color);
        art.obstacle(center,size);
    };
    const auto surface=[&](Finish finish,float left,float right,float front,float rear,float lift,Color color) {
        const auto at=[&](float x,float z) {
            const auto corner=site.at(x,z);
            return V3{x,city.elevation(corner.x,corner.z)-site.door.y+lift,z};
        };
        art.bucket[finish].quad(at(left,front),at(right,front),at(right,rear),at(left,rear),color,{0,1,0});
    };
    surface(Cement,-width,width,0.f,-depth,.035f,{.59f,.61f,.60f,1});
    for (unsigned section=0;section<9;++section) {
        const float span=site.apron/9.f;
        surface(FoundryPaving,-opening-.3f,opening+.3f,span*float(section+1u),span*float(section),.033f,stone);
    }
    for (const float side:{-1.f,1.f}) {
        const float widthAtDoor=width-opening;
        solid(RusticatedStone,{side*(opening+widthAtDoor*.5f),1.53f,-.21f},
            {widthAtDoor,3.64f,.42f},stone);
        solid(BoardConcrete,{side*(width-.19f),1.89f,-depth*.5f},
            {.38f,4.33f,depth},stone);
        art.cube(AnodizedTrim,{side*(opening+.048f),1.60f,.041f},{.091f,3.20f,.22f},steel);
        const float x=side*2.35f;
        surface(RoadPaint,x-.045f,x+.045f,-4.40f,-10.65f,.044f,teal);
    }
    surface(RoadPaint,-2.35f,2.35f,-10.56f,-10.65f,.044f,teal);
    solid(BoardConcrete,{0,1.89f,-depth+.19f},{width*2.f,4.33f,.38f},stone);
    solid(RusticatedStone,{0,3.78f,-.21f},{width*2.f,1.13f,.42f},stone);
    solid(Roof,{0,garageCeiling,-depth*.5f},{width*2.f+.20f,.33f,depth+.19f},steel);
    art.cube(SignHousing,{0,3.62f,.095f},{5.9f,.53f,.17f},steel);
    lettering(art,NeutralDiffuser,site.label(),{0,3.62f,.187f},{1,0,0},{0,1,0},.036f,teal);
    art.cube(WeatheredMetal,{0,3.20f,.64f},{opening*2.f+.44f,.14f,1.54f},steel);
    art.cube(WarmDiffuser,{0,3.114f,.66f},{opening*1.72f,.037f,.11f});
    art.art.lights.push_back(stripLight({0,3.07f,.66f},{0,-1,.21f},{2.42f,0,0},.05f,
        940.f,13.f,.43f,1.09f,gfx::lightColorTemperature(3200.f)));
    art.art.lights.push_back(stripLight({0,3.72f,-8.22f},{0,-1,0},{2.12f,0,0},.08f,
        1420.f,12.f,.49f,1.12f,gfx::lightColorTemperature(4400.f)));

    art.cube(Timber,{0,5.55f,-7.f},{15.9f,2.89f,11.4f},cedar);
    art.cube(Roof,{0,7.10f,-6.84f},{16.5f,.23f,12.15f},steel);
    art.cube(BoardConcrete,{0,4.24f,-.81f},{15.9f,.25f,1.79f},stone);
    art.cube(WeatheredMetal,{0,4.76f,-.04f},{15.8f,.072f,.071f},steel);
    for (float x=-7.9f;x<=7.9f;x+=.45f)
        art.cube(WeatheredMetal,{x,4.55f,-.04f},{.046f,.47f,.056f},steel);
    for (const float x:{-5.22f,-1.74f,1.74f,5.22f}) {
        art.cube(SignHousing,{x,5.70f,-1.276f},{2.82f,1.74f,.081f},steel);
        art.cube(WarmWindow,{x,5.70f,-1.224f},{2.64f,1.56f,.044f},{.77f,.67f,.54f,1});
        art.cube(AnodizedTrim,{x,5.70f,-1.196f},{.058f,1.64f,.044f},steel);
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
