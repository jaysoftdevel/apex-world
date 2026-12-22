#include "materials.hpp"
#include "art.hpp"
#include "road_surface.hpp"
#include "street_inlay.hpp"

#include "paving_material.hpp"
#include "highway_concrete.hpp"
#include <jsd/assets.hpp>

namespace relay::scenery {

void landscapeTexture(Art& a,const std::filesystem::path& assets) {
    const auto root=assets/"scans"/"ground";
    const auto gravel=textureSet(a,root/"diff.jpg",root/"nor_gl.jpg",root/"arm.jpg");
    const auto soil=preparedFinish(a,assets/"materials","park-soil").surface;
    bindFinish(a,Ground,soil,3.8f,.70f,{38.f,.16f,.19f,.28f});
    auto& ground=a.finish[Ground];
    ground.macroVariation=.53f;
    ground.occlusionStrength=.73f;
    ground.wetness=.30f;
    ground.wetnessVariation=.77f;
    ground.indirectSpecular=.54f;

    a.material(Shoulder,{.53f,.51f,.47f,1},.99f,false);
    bindFinish(a,Shoulder,gravel,2.52f,.68f,{40.f,.14f,.22f,.26f});
    auto& verge=a.finish[Shoulder];
    verge.macroVariation=.39f;
    verge.wetness=.22f;
    verge.wetnessVariation=.53f;
    verge.clearcoatRoughness=.67f;
}

void workshopMaterials(Art& a,const std::filesystem::path& assets,bool indoors) {
    const auto root=assets/"workshop";
    const auto steel=textureSet(a,root/"steel-color.png",root/"steel-normal.png",root/"steel-orm.png");
    a.material(Steel,{.58f,.63f,.67f,1},indoors?.58f:.64f);
    bindFinish(a,Steel,steel,1.45f,.40f,{57.f,.080f,.096f,.16f});
    auto& clean=a.finish[Steel];
    clean.metallic=.79f;
    clean.clearcoat=.08f;
    clean.clearcoatRoughness=.26f;
    clean.macroVariation=indoors?.09f:.15f;

    a.material(WeatheredMetal,{.57f,.55f,.51f,1},.84f);
    bindFinish(a,WeatheredMetal,steel,1.85f,.54f,{37.f,.15f,.17f,.27f});
    auto& weathered=a.finish[WeatheredMetal];
    weathered.metallic=.49f;
    weathered.macroVariation=indoors?.28f:.41f;
    weathered.wetness=indoors?0.f:.16f;

    if (indoors) {
        const auto concrete=textureSet(a,root/"concrete-color.png",root/"concrete-normal.png",root/"concrete-orm.png");
        a.material(Cement,{.61f,.60f,.57f,1},.95f);
        bindFinish(a,Cement,concrete,2.8f,.54f,{43.f,.14f,.18f,.21f});
        a.finish[Cement].macroVariation=.25f;
    }
}

void roadTextures(Art& a,const std::filesystem::path& assets) {
    // One small, seamless sheet shared by all sign trays. Along-grain scratches
    // affect both specular width and relief and fade out through filtered mips.
    const auto aluminum=a.uploadToRenderer([](auto& renderer) {
        return bakeSurfaceMaps(renderer,256,.25f,[](float u,float v,uint32_t index) {
            const float brush=tileNoise(u,v,6,239,7813u)-.5f;
            const float swath=tileNoise(u,v,3,33,8367u)-.5f;
            const float grain=random01(index+16723u)-.5f;
            const float shade=.139f*brush+.081f*swath+.027f*grain;
            return SurfacePixel{{.856f+shade,.881f+shade,.898f+shade},
                .32f*brush+.18f*swath+.047f*grain,.39f-.17f*brush+.07f*swath,1.f,.84f};
        });
    });
    a.material(BrushedAluminum,{1,1,1,1},1.f);
    auto& sheet=a.finish[BrushedAluminum];
    aluminum.bind(sheet);
    sheet.metallic=1.f;
    sheet.anisotropy=.34f;
    sheet.clearcoat=.08f;
    sheet.clearcoatRoughness=.35f;
    sheet.wetness=.30f;
    sheet.probeReflectionsOnly=true;

    const auto materials=assets/"materials";
    // The entire network shares one mip chain. The world projection supplies
    // the local mix across road pieces, intersections, ramps and airfields.
    const auto asphalt=stagePaving(a,PavingMix::Asphalt);
    a.material(CityAsphalt,{.97f,.99f,1.f,1.f},.98f,false);
    bindFinish(a,CityAsphalt,asphalt,aggregateMetres,.69f,{115.f,.039f,.056f,.092f});
    auto& road=a.finish[CityAsphalt];
    road.projection=gfx::TextureProjection::Pavement;
    road.wetness=.94f;
    road.wetnessVariation=.94f;
    road.clearcoatRoughness=.39f;
    road.macroVariation=0.f;
    road.receivesTireDecals=true;

    // A denser, darker binder in the repair with its own local grain scale.
    auto& repair=a.finish[RoadRepair];
    repair=road;
    repair.textureScale=1.f/2.63f;
    repair.albedo={.74f,.758f,.795f,1};
    repair.roughness=.94f;
    repair.normalScale=.47f;
    repair.wetness*=.79f;
    repair.wetnessVariation=.65f;
    repair.clearcoatRoughness=.37f;
    repair.detail={112.f,.024f,.026f,.061f};

    repair.depthBias=.5f;

    // Build the inlay atlas once for the whole road network. No material
    // creation or image synthesis occurs during streaming or drawing.
    if (a.loadHeartbeat) a.loadHeartbeat();
    auto atlas=inlay::bake();
    const auto stage=[&](jsd::Image& image,SurfaceMapChannel channel) {
        const auto id=a.uploadToRenderer([&](auto& renderer) {
            return stageSurfaceMap(renderer,std::move(image),channel,256,inlay::cutoff);
        });
        a.art.preparedTextures.push_back(id);
        return id;
    };
    a.material(StreetInlay,{1,1,1,1},1.f,false);
    auto& insert=a.finish[StreetInlay];
    insert.albedoTexture=stage(atlas.albedo,SurfaceMapChannel::Cutout);
    insert.normalTexture=stage(atlas.normal,SurfaceMapChannel::Normal);
    insert.ormTexture=stage(atlas.orm,SurfaceMapChannel::Orm);
    insert.projection=gfx::TextureProjection::UV;
    insert.textureScale=1.f;
    insert.normalScale=.93f;
    insert.metallic=1.f;
    insert.alphaMode=gfx::AlphaMode::Mask;
    insert.alphaCutoff=inlay::cutoff;
    insert.wetness=.78f;
    insert.wetnessVariation=.87f;
    insert.clearcoatRoughness=.28f;
    insert.receivesTireDecals=true;
    insert.depthBias=1.f;

    auto& gutter=a.finish[RunoffChannel];
    gutter=road;
    preparedFinish(a,materials,"channel-silt",false,64).surface.bind(gutter);
    gutter.projection=gfx::TextureProjection::WeatheredUV;
    gutter.textureScale=1.f;
    gutter.normalScale=.74f;
    gutter.roughness=.91f;
    gutter.depthBias=.45f;
    gutter.wetness=.99f;
    gutter.wetnessVariation=.96f;
    gutter.parallaxDepthMetres=0.f;
    gutter.receivesTireDecals=false;

    const auto wetFilm=preparedFinish(a,assets/"materials","puddle-ripples",false,256,false).surface;
    wetFilm.bind(a.finish[StandingWater]);
    a.finish[StandingWater].normalScale=.11f;
    a.finish[StandingWater].occlusionStrength=.12f;
    const auto river=preparedFinish(a,assets/"materials","harbor-ripples",false,128,false).surface;
    bindFinish(a,HarborWater,river,5.75f,.36f);
    auto& water=a.finish[HarborWater];
    water.clearcoatRoughness=.152f;
    water.wetness=.69f;
    water.occlusionStrength=.19f;
    water.macroVariation=.10f;
}

void streetFinishes(Art& a,const std::filesystem::path& assets) {
    auto& cast=a.finish[HighwayCast];
    cast=highwayCastFinish(a.finish[Cement]);
    stagePaving(a,PavingMix::Cast).bind(cast);

    a.material(RoundaboutSetts,{.92f,.89f,.85f,1},.92f,false);
    auto& setts=a.finish[RoundaboutSetts];
    preparedFinish(a,assets/"materials","roundabout-setts",false,128).surface.bind(setts);
    setts.projection=gfx::TextureProjection::WeatheredUV;
    setts.textureScale=1.f;
    setts.normalScale=.78f;
    setts.wetness=.69f;
    setts.wetnessVariation=.74f;
    setts.depthBias=.8f;
    a.material(RegattaCanvas,{1.f,.99f,.98f,1},.94f);
    auto& fabric=a.finish[RegattaCanvas];
    fabric.doubleSided=true;
    preparedFinish(a,assets/"materials","regatta-canvas",false,128).surface.bind(fabric);
    fabric.projection=gfx::TextureProjection::UV;
    fabric.textureScale=1.f;
    fabric.normalScale=.38f;
    fabric.wetness=.34f;
    fabric.emissive={.012f,.056f,.062f,1.f};
    a.material(FlutedZinc,{.91f,.94f,.99f,1},.91f);
    bindFinish(a,FlutedZinc,preparedFinish(a,assets/"materials","fluted-zinc",false,64).surface,2.1f,.68f);
    a.finish[FlutedZinc].metallic=.86f;
    a.finish[FlutedZinc].wetness=.43f;

    const auto stone=preparedFinish(a,assets/"materials","sidewalk-concrete",false,512).surface;
    a.material(Paving,{.61f,.596f,.571f,1},.98f,false);
    bindFinish(a,Paving,stone,2.4f,.55f,{49.f,.14f,.17f,.27f});
    auto& p=a.finish[Paving];
    p.wetness=.34f;
    p.wetnessVariation=.88f;
    p.clearcoatRoughness=.52f;
    p.macroVariation=.37f;

    const auto roadPaint=preparedFinish(a,assets/"materials","road-paint",false,256).surface;
    auto& paint=a.finish[RoadPaint];
    roadPaint.bind(paint);
    paint.projection=gfx::TextureProjection::WeatheredUV;
    paint.textureScale=1.66f;
    // The paint maps already contain aggregate chips, bead relief and differentiated roughness.
    paint.normalScale=.43f;
    paint.roughness=.68f;
    paint.wetness=.37f;
    paint.wetnessVariation=.86f;
    paint.clearcoatRoughness=.36f;

    const auto sheeting=preparedFinish(a,assets/"materials","sign-sheeting",false,128,false).surface;
    for (const auto slot:{GuideBoard,RouteBlue,SignWhite,SignYellow}) {
        bindFinish(a,slot,sheeting,.54f,.13f);
        auto& sign=a.finish[slot];
        sign.clearcoat=.10f;
        sign.clearcoatRoughness=.31f;
        sign.wetness=.13f;
    }

    const auto tactile=preparedFinish(a,assets/"materials","tactile-studs").surface;
    a.material(TactilePaving,{.74f,.60f,.34f,1},.96f,false);
    bindFinish(a,TactilePaving,tactile,.72f,.68f,{49.f,.13f,.15f,.22f});
    a.finish[TactilePaving].macroVariation=.18f;
    a.finish[TactilePaving].wetness=.27f;
    a.finish[TactilePaving].wetnessVariation=.77f;
    a.finish[TactilePaving].clearcoatRoughness=.47f;

    const auto iron=preparedFinish(a,assets/"materials","iron-tread").surface;
    a.material(CastIron,{.40f,.39f,.36f,1},.79f,false);
    bindFinish(a,CastIron,iron,.77f,.56f,{55.f,.10f,.13f,.26f});
    a.finish[CastIron].metallic=.62f;
    a.finish[CastIron].wetness=.53f;
    a.finish[CastIron].wetnessVariation=.61f;
    a.finish[CastIron].clearcoatRoughness=.34f;
    a.finish[CastIron].anisotropy=.16f;
}

void foundryFinishes(Art& a,const std::filesystem::path& assets) {
    const auto kerb=stagePaving(a,PavingMix::Kerb);
    a.material(FoundryKerb,{.69f,.67f,.63f,1},.96f,false);
    kerb.bind(a.finish[FoundryKerb]);
    a.finish[FoundryKerb].projection=gfx::TextureProjection::WeatheredUV;
    a.finish[FoundryKerb].textureScale=1.f;
    a.finish[FoundryKerb].normalScale=.68f;
    a.finish[FoundryKerb].macroVariation=0.f;
    a.finish[FoundryKerb].wetness=.36f;
    a.finish[FoundryKerb].wetnessVariation=.76f;
    a.finish[FoundryKerb].clearcoat=.045f;
    a.finish[FoundryKerb].clearcoatRoughness=.57f;
    a.finish[FoundryKerb].detail={44.f,.065f,.086f,.11f};

    const auto paving=preparedFinish(a,assets/"materials","quarry-setts").surface;
    a.material(FoundryPaving,{.64f,.63f,.60f,1},.96f,false);
    paving.bind(a.finish[FoundryPaving]);
    a.finish[FoundryPaving].normalScale=.66f;
    a.finish[FoundryPaving].macroVariation=.53f;
    a.finish[FoundryPaving].wetness=.29f;
    a.finish[FoundryPaving].wetnessVariation=.85f;
    a.finish[FoundryPaving].clearcoatRoughness=.50f;
    a.finish[FoundryPaving].detail={34.f,.18f,.22f,.26f};
    a.finish[PromenadeSetts]=a.finish[FoundryPaving];
    a.finish[PromenadeSetts].projection=gfx::TextureProjection::UV;
    a.finish[PromenadeSetts].textureScale=1.f;
    const auto masonry=preparedFinish(a,assets/"materials","limestone-ashlar").surface;
    a.material(FoundryStone,{.81f,.77f,.71f,1},.97f);
    bindFinish(a,FoundryStone,masonry,3.6f,.62f,{35.f,.16f,.22f,.24f});
    a.finish[FoundryStone].macroVariation=.47f;
}

void outdoorFinishProfiles(Art& a) {
    // Use the existing marine metal maps for exposed bridge webs and painted rail hardware.
    const auto& marine=a.finish[MarineSteel];
    bindFinish(a,BridgeSteel,{marine.albedoTexture,marine.normalTexture,marine.ormTexture,
        marine.virtualTexture},1.66f,.43f,{43.f,.10f,.12f,.25f});
    auto& bridge=a.finish[BridgeSteel];
    bridge.roughness=.73f;
    bridge.metallic=.56f;
    bridge.clearcoat=.12f;
    bridge.clearcoatRoughness=.38f;
    bridge.macroVariation=.31f;
    bridge.wetness=.18f;
    bridge.wetnessVariation=.64f;

    auto& loam=a.finish[MeadowSoil];
    loam.wetness=.24f;
    loam.detail={34.f,.18f,.18f,.15f};
    auto& orchard=a.finish[OrchardSoil];
    orchard.wetness=.32f;
    orchard.detail={39.f,.16f,.26f,.23f};
    auto& silt=a.finish[ShoreSoil];
    silt.wetness=.41f;
    silt.indirectSpecular=.72f;
    silt.wetnessVariation=.82f;
    silt.clearcoatRoughness=.46f;
    silt.normalScale=.38f;
    silt.detail={47.f,.12f,.11f,.22f};
    auto& gravel=a.finish[GravelShoulder];
    gravel.wetness=.30f;
    gravel.wetnessVariation=.78f;
    gravel.normalScale=.79f;
    gravel.detail={30.f,.14f,.20f,.22f};

    for (const auto slot:{Lawn,BankGrass,OrchardLawn}) {
        auto& grass=a.finish[slot];
        // Clipped lawns, rough riverbanks and orchard understory differ
        // in blade spacing, grazing response and rain retention.
        const bool bank=slot==BankGrass,clipped=slot==Lawn;
        grass.normalScale=bank?.53f:clipped?.36f:.45f;
        grass.detail={bank?39.f:clipped?64.f:49.f,.086f,bank?.16f:.115f,.155f};
        grass.macroVariation=bank?.53f:clipped?.30f:.43f;
        grass.diffuseWrap=.18f;
        grass.sheen=clipped?.048f:.071f;
        grass.wetness=bank?.21f:clipped?.11f:.15f;
        grass.wetnessVariation=.60f;
        grass.indirectSpecular=.49f;
    }
    auto& bark=a.finish[FineBark];
    bark.detail={56.f,.14f,.18f,.20f};
    auto& path=a.finish[ParkGravel];
    path.wetnessVariation=.83f;
    path.normalScale=.65f;
    path.detail={36.f,.15f,.21f,.24f};
    auto& boardwalk=a.finish[Boardwalk];
    boardwalk.normalScale=.59f;
    boardwalk.roughness=.88f;
    boardwalk.clearcoatRoughness=.52f;
    boardwalk.wetnessVariation=.75f;
}

} // namespace relay::scenery
