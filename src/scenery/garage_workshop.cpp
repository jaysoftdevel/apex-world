#include "facilities.hpp"
#include "materials.hpp"
#include "workshop_interiors.hpp"

#include <frontier/platform.hpp>

namespace relay::scenery {

void serviceModule(Art& a,V3 origin,Color paint) {
    const Color raw{.76f,.71f,.61f,1};
    a.rounded(Cement,origin+V3{0,.117f,0},{2.16f,.23f,1.05f},{.70f,.65f,.58f,1});
    a.rounded(WeatheredMetal,origin+V3{.27f,.77f,-.05f},{1.43f,1.10f,.76f},paint);
    a.rounded(Charcoal,origin+V3{.27f,.79f,.352f},{1.31f,.93f,.079f},{.73f,.69f,.61f,1});
    for (int grille=0;grille<8;++grille) {
        const V3 lip=origin+V3{.088f,.409f+float(grille)*.092f,.405f};
        a.cube(Steel,lip,{.83f,.043f,.063f},raw);
    }
    a.rounded(WeatheredMetal,origin+V3{.735f,.83f,.426f},{.26f,.49f,.147f},paint);
    a.rounded(Charcoal,origin+V3{.735f,.93f,.506f},{.181f,.17f,.032f});
    a.cube(BlueLamp,origin+V3{.737f,.937f,.527f},{.126f,.074f,.019f},{.60f,.77f,.73f,1});
    for (int x=0;x<3;++x)
        a.cube(Accent,origin+V3{.673f+.061f*float(x),.77f,.519f},{.028f,.032f,.031f},raw);
    a.pipe(Steel,std::array{origin+V3{-.585f,.266f,.25f},origin+V3{-.585f,1.21f,.25f},
        origin+V3{-.51f,1.31f,.207f},origin+V3{-.303f,1.31f,.107f}},.089f,raw);
    a.pipe(WeatheredMetal,std::array{origin+V3{-.87f,.24f,.16f},origin+V3{-.87f,1.98f,.16f},
        origin+V3{-.80f,2.09f,.14f},origin+V3{-.57f,2.15f,.09f},
        origin+V3{-.48f,2.25f,.07f},origin+V3{-.48f,2.57f,.07f}},.103f,paint);
    for (const float height:{.31f,.52f,1.19f,1.93f,2.43f})
        a.cyl(Steel,origin+V3{-.87f+(height>2.1f?.39f:0.f),height,height>2.1f?.07f:.16f},
            {.24f,.073f,.24f},raw);
    const V3 valve=origin+V3{-.87f,.93f,.31f};
    std::array<V3,17> wheel;
    for (unsigned i=0;i<wheel.size();++i) {
        const float angle=float(i)*2.f*rf::pi/float(wheel.size()-1);
        wheel[i]=valve+V3{std::cos(angle)*.157f,std::sin(angle)*.157f,.05f};
    }
    a.pipe(Vermilion,wheel,.020f,{.79f,.69f,.58f,1});
    a.beam(Steel,valve-V3{.138f,0,-.05f},valve+V3{.138f,0,.05f},.034f,.032f,raw);
    a.beam(Steel,valve-V3{0,.138f,-.05f},valve+V3{0,.138f,.05f},.034f,.032f,raw);
}
void ventSteam(Art& a,V3 outlet,float size) {
    gfx::FogVolume plume;
    plume.position=outlet+V3{0,size*.96f,0};
    plume.halfExtent={size*.72f,size,size*.72f};
    plume.albedo={.79f,.85f,.88f,1};
    plume.density=.115f/size;
    plume.noiseScale=1.43f/size;
    plume.anisotropy=.41f;
    plume.velocity={.18f,.62f,.07f};
    a.art.plumes.push_back(plume);
}
} // namespace relay::scenery

namespace relay {

using namespace scenery;

WorldArt buildShowroom(gfx::Renderer& renderer,Facility facility) {
    const auto& site=cityLayout().facility(facility);
    const unsigned tier=unsigned(site.tier());
    Art a(renderer,{.74f,.79f,.72f,1});
    auto& env=a.art.environment;
    env.sunIntensity=.32f;
    env.sunDirection=rf::normalized(V3{.33f,.76f,.52f});
    env.skyColor={.49f,.55f,.63f,1};
    env.groundColor={.32f,.30f,.29f,1};
    env.ambientIntensity=.58f;
    env.fogDensity=0.f;
    env.atmosphere.enabled=false;
    env.bloomScale=.54f;
    const bool luxury=site.tier()>=DealerTier::Premium;
    const auto finishRoot=rf::executableDirectory()/"assets"/"glassport"/"materials";
    const auto bind=[&](Finish slot,const char* name,Color color,float roughness,float span) {
        a.material(slot,color,roughness);
        bindFinish(a,slot,preparedFinish(a,finishRoot,name,false,256).surface,span,.36f);
    };
    if (tier==0) {
        bind(BoardConcrete,"board-concrete",{.64f,.66f,.66f,1},.85f,1.83f);
        bind(LimeRender,"lime-render",{.69f,.70f,.68f,1},.88f,1.30f);
        bind(PressedSteel,"pressed-steel",{.63f,.67f,.69f,1},.62f,1.2f);
    } else if (tier==1) {
        bind(InteriorAcoustic,"acoustic-panels",{.67f,.72f,.73f,1},.89f,1.15f);
        bind(InteriorPlaster,"painted-room",{.78f,.79f,.74f,1},.84f,1.36f);
    } else if (tier==2) {
        bind(InteriorOak,"parquet",{.48f,.33f,.23f,1},.56f,.92f);
        bind(InteriorLinen,"curtain-linen",{.76f,.71f,.65f,1},.81f,.64f);
    } else {
        bind(RusticatedStone,"rusticated-stone",{.49f,.52f,.56f,1},.55f,.81f);
        bind(AnodizedTrim,"pitted-galvanized",{.60f,.53f,.40f,1},.30f,.62f);
        a.finish[AnodizedTrim].metallic=.74f;
    }
    const auto floor=bakeSurfaceMaps(renderer,256,.44f,[tier,luxury](float u,float v,uint32_t seed) {
        const float matrix=tileNoise(u,v,23,29,3591u);
        const float grains=tileNoise(u,v,116,103,4319u);
        const float stone=smooth((grains-.57f)*4.7f);
        const float mottling=tileNoise(u,v,9,13,7211u);
        const float veins=std::abs(std::sin(rf::pi*(u*5.f-v*3.f+mottling*.65f)));
        const float vein=(1.f-smooth((veins-.024f)*7.5f))*(.45f+.55f*matrix);
        const float pores=(1.f-smooth((grains-.21f)*3.9f))*smooth((matrix-.45f)*4.5f);
        const float closer=.73f+.125f*matrix-.073f*mottling;
        const float shade=luxury?closer+.11f*stone-(tier==3?.155f:.065f)*vein:
            closer+.063f*stone-.13f*pores;
        const float height=.36f+.13f*matrix+.10f*stone+.018f*(random01(seed*16487u)-.5f)-.07f*pores;
        const float rough=luxury?.74f+.22f*matrix-.129f*stone+.059f*vein:
            .80f+.13f*matrix-.041f*stone+.080f*pores;
        return SurfacePixel{{shade,shade*(luxury?.984f:.996f),shade*(luxury?.966f:1.021f)},height,
            rough,.956f+.042f*grains-.075f*pores};
    });
    a.finish[Cement].albedo=std::array{Color{.46f,.48f,.49f,1},Color{.68f,.71f,.69f,1},
        Color{.54f,.50f,.45f,1},Color{.40f,.43f,.48f,1}}[tier];
    bindFinish(a,Cement,floor,luxury?1.84f:2.65f,luxury?.19f:.48f,{55.f,.082f,.074f,.17f});
    a.finish[Cement].roughness=luxury?.42f:.87f;
    a.finish[Cement].clearcoat=luxury?.27f:.04f;
    a.finish[Cement].clearcoatRoughness=luxury?.23f:.41f;
    a.art.probes.push_back({560u+tier,{0,2.38f,0},{25.f,12.f,25.f},0,175,3.8f});
    dealerShowroom(a,site,false,true);
    a.flush();
    dealerShowroom(a,site,true,true);
    a.flush();
    a.art.indexBatches();
    return std::move(a.art);
}

WorldArt buildGarage(gfx::Renderer& renderer,WorkshopRoom room,const GarageSite* site) {
    if (site && site->kind==Facility::Safehouse) return buildSafehouseShowroom(renderer);
    if (site && site->workshopBranch()!=WorkshopBranch::Count)
        return buildWorkshopInterior(renderer,*site,room);
    return buildWorkshopInterior(renderer,room);
}

} // namespace relay
