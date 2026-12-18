#include "materials.hpp"
#include "art.hpp"
#include "road_surface.hpp"

#include <jsd/asset_package.hpp>
#include <jsd/assets.hpp>

namespace relay::scenery {

void landscapeTexture(Art& a,const std::filesystem::path& assets) {
    const auto root=assets/"scans"/"ground";
    const auto gravel=textureSet(a,root/"diff.jpg",root/"nor_gl.jpg",root/"arm.jpg");
    const auto soil=preparedFinish(a,assets/"materials","park-soil").surface;
    bindFinish(a,Ground,soil,3.8f,.78f,{38.f,.23f,.23f,.32f});
    auto& ground=a.finish[Ground];
    ground.macroVariation=.58f;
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
    // Keep the shared road chain resident at the selected texture limit before the first drive.
    const auto materials=assets/"materials";
    const bool scanned=jsd::assetFileExists(materials/"photo-asphalt.mip");
    const auto asphalt=preparedFinish(a,materials,scanned?"photo-asphalt":"rolled-asphalt",false,1024).surface;
    const Color tint=scanned?Color{.99f,.993f,1.f,1.f}:Color{.60f,.604f,.615f,1};
    a.material(CityAsphalt,tint,.99f,false);
    // The scan already resolves stone chips below the scale of the procedural grain.
    const auto grain=scanned?gfx::MaterialDetail{96.f,.030f,.017f,.083f}:
        gfx::MaterialDetail{84.f,.059f,.073f,.17f};
    bindFinish(a,CityAsphalt,asphalt,asphaltTileMetres,scanned?.58f:.51f,grain);
    auto& road=a.finish[CityAsphalt];
    road.projection=gfx::TextureProjection::UV;
    road.textureScale=scanned?asphaltTileMetres/6.f:1.f;
    road.wetness=.91f;
    road.wetnessVariation=scanned?.87f:.92f;
    road.clearcoatRoughness=.39f;
    // The terrain vertices already carry broad pavement age and traffic polishing.
    // With the photographic aggregate this avoids a second, competing noise pattern.
    road.macroVariation=scanned?.12f:.17f;
    road.parallaxDepthMetres=scanned?.003f:.007f;
    road.receivesTireDecals=true;

    auto& repair=a.finish[RoadRepair];
    repair=road;
    const auto inlay=preparedFinish(a,materials,"asphalt-inlay",false,128).surface;
    inlay.bind(repair);
    repair.textureScale=asphaltTileMetres/2.4f;
    repair.albedo={.94f,.955f,.97f,1};
    repair.roughness=.94f;
    repair.normalScale=.47f;
    repair.wetness*=.79f;
    repair.wetnessVariation=.65f;
    repair.clearcoatRoughness=.43f;
    repair.detail={112.f,.024f,.026f,.061f};
    repair.macroVariation=.079f;
    repair.parallaxDepthMetres=0.f;
    repair.depthBias=.5f;

    auto& gutter=a.finish[RunoffChannel];
    gutter=road;
    preparedFinish(a,materials,"channel-silt",false,64).surface.bind(gutter);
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
    a.material(RoundaboutSetts,{.92f,.89f,.85f,1},.92f,false);
    auto& setts=a.finish[RoundaboutSetts];
    preparedFinish(a,assets/"materials","roundabout-setts",false,128).surface.bind(setts);
    setts.projection=gfx::TextureProjection::UV;
    setts.textureScale=1.f;
    setts.normalScale=.78f;
    setts.wetness=.69f;
    setts.wetnessVariation=.74f;
    setts.depthBias=.8f;
    a.material(RegattaCanvas,{1.f,.99f,.98f,1},.94f);
    auto& fabric=a.finish[RegattaCanvas];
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
    paint.textureScale=1.66f;
    // The paint maps already contain aggregate chips, bead relief and differentiated roughness.
    paint.normalScale=.31f;
    paint.roughness=.73f;
    paint.wetness=.19f;
    paint.wetnessVariation=.86f;
    paint.clearcoatRoughness=.49f;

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
    const auto kerb=preparedFinish(a,assets/"materials","granite-kerb").surface;
    a.material(FoundryKerb,{.69f,.67f,.63f,1},.96f,false);
    kerb.bind(a.finish[FoundryKerb]);
    a.finish[FoundryKerb].normalScale=.53f;
    a.finish[FoundryKerb].macroVariation=.36f;
    a.finish[FoundryKerb].wetness=.36f;
    a.finish[FoundryKerb].wetnessVariation=.76f;
    a.finish[FoundryKerb].clearcoat=.045f;
    a.finish[FoundryKerb].clearcoatRoughness=.57f;
    a.finish[FoundryKerb].detail={41.f,.15f,.19f,.22f};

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
    silt.indirectSpecular=.65f;
    silt.normalScale=.38f;
    silt.detail={47.f,.12f,.11f,.22f};
    auto& gravel=a.finish[GravelShoulder];
    gravel.wetness=.30f;
    gravel.wetnessVariation=.78f;
    gravel.normalScale=.79f;
    gravel.detail={30.f,.14f,.20f,.22f};

    for (const auto slot:{Lawn,BankGrass,OrchardLawn}) {
        auto& grass=a.finish[slot];
        grass.normalScale=.41f;
        grass.detail={58.f,.115f,.135f,.16f};
        grass.macroVariation=.42f;
        grass.wetness=.11f;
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
