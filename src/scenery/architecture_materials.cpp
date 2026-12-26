#include "materials.hpp"
#include "vegetation_maps.hpp"
#include "paving_material.hpp"
#include "art.hpp"
#include "road_surface.hpp"

#include <jsd/assets.hpp>

namespace relay::scenery {

void architectureFinishes(Art& a,const std::filesystem::path& assets) {
    const auto brick=scannedFinish(a,assets/"scans"/"masonry","arm.jpg");
    a.material(Brick,{.89f,.85f,.81f,1},1.f);
    bindFinish(a,Brick,brick,2.f,.72f,{39.f,.074f,.09f,.19f});
    a.finish[Brick].macroVariation=.49f;

    const auto concrete=scannedFinish(a,assets/"scans"/"concrete");
    a.material(Cement,{.68f,.667f,.647f,1},1.f);
    bindFinish(a,Cement,concrete,2.8f,.50f,{38.f,.084f,.10f,.18f});
    a.finish[Cement].macroVariation=.52f;
    auto& apron=a.finish[CircuitApron];
    apron=a.finish[Cement];
    apron.albedo={.61f,.635f,.650f,1};
    apron.castShadow=false;
    apron.wetness=.43f;
    apron.clearcoatRoughness=.38f;

    enum StandardMap { Plaster, SidingMap, LawnMap, MetalSheet, Slate, Felt, Glazing, TimberMap, BarkMap, Leaf };
    constexpr std::array standard{
        FinishTexture{"roughcast"},FinishTexture{"timber-siding"},FinishTexture{"cut-lawn"},
        FinishTexture{"corrugated-zinc"},FinishTexture{"slate-roof"},FinishTexture{"felt-roof"},
        FinishTexture{"clear-glass",false,32,false},FinishTexture{"weathered-timber"},
        FinishTexture{"oak-bark"},FinishTexture{"broadleaf"}
    };
    const auto maps=preparedFinishes(a,assets/"materials",standard);

    a.material(Stucco,{.79f,.762f,.716f,1},.97f);
    bindFinish(a,Stucco,maps[Plaster].surface,2.40f,.46f,{48.f,.122f,.164f,.20f});
    a.finish[Stucco].macroVariation=.40f;

    a.material(Siding,{.75f,.73f,.70f,1},.91f);
    bindFinish(a,Siding,maps[SidingMap].surface,2.16f,.58f,{45.f,.11f,.14f,.22f});
    // Horizontal siding courses align on both exterior wall axes.
    a.finish[Siding].projection=gfx::TextureProjection::UV;
    a.finish[Siding].macroVariation=.30f;

    a.material(Lawn,{.43f,.55f,.34f,1},.97f,false);
    bindFinish(a,Lawn,maps[LawnMap].surface,1.63f,.49f,{31.f,.19f,.16f,.24f});
    a.finish[Lawn].macroVariation=.57f;

    a.material(CorrugatedMetal,{.59f,.61f,.61f,1},.83f);
    bindFinish(a,CorrugatedMetal,maps[MetalSheet].surface,3.65f,.69f,{31.f,.12f,.12f,.24f});
    a.finish[CorrugatedMetal].metallic=.68f;
    a.finish[CorrugatedMetal].macroVariation=.34f;
    a.finish[CorrugatedMetal].clearcoat=.095f;
    a.finish[CorrugatedMetal].clearcoatRoughness=.36f;

    a.material(RoofTile,{.52f,.49f,.48f,1},.95f);
    bindFinish(a,RoofTile,maps[Slate].surface,2.88f,.62f,{34.f,.17f,.21f,.23f});
    a.finish[RoofTile].macroVariation=.43f;

    a.material(Roof,{.31f,.325f,.338f,1},.96f,false);
    bindFinish(a,Roof,maps[Felt].surface,3.6f,.48f,{42.f,.14f,.19f,.16f});
    a.finish[Roof].macroVariation=.47f;

    for (const auto slot:{Glass,DisplayGlass,ArchitecturalGlass,CurtainGlass}) {
        const bool curtain=slot==CurtainGlass;
        bindFinish(a,slot,maps[Glazing].surface,curtain?3.2f:2.55f,curtain?.024f:.041f);
        auto& pane=a.finish[slot];
        pane.clearcoatRoughness=std::max(pane.clearcoatRoughness,curtain?.123f:.100f);
        pane.occlusionStrength=.25f;
    }

    a.material(Timber,{.55f,.48f,.39f,1},.91f);
    bindFinish(a,Timber,maps[TimberMap].surface,2.45f,.66f,{38.f,.19f,.19f,.27f});
    a.finish[Timber].macroVariation=.45f;

    a.material(Bark,{.48f,.42f,.34f,1},.95f);
    bindFinish(a,Bark,maps[BarkMap].surface,1.70f,.68f,{32.f,.19f,.24f,.22f});
    a.finish[Bark].macroVariation=.37f;

    a.material(Foliage,{.34f,.44f,.24f,1},.94f);
    a.material(FoliageDark,{.25f,.34f,.18f,1},.96f);
    for (const auto slot:{Foliage,FoliageDark}) {
        bindFinish(a,slot,maps[Leaf].surface,1.12f,.34f);
        a.finish[slot].macroVariation=.41f;
        // Dense hedge volumes transmit less light than the sunlit outer leaves.
        const bool dense=slot==FoliageDark;
        auto& leaf=a.finish[slot];
        leaf.sheen=dense?.055f:.095f;
        leaf.diffuseWrap=dense?.18f:.23f;
        leaf.subsurface=dense?.16f:.26f;
        leaf.subsurfaceRadius=dense?.016f:.024f;
        leaf.subsurfaceColor={.46f,.65f,.24f,1};
        leaf.thinTransmission=dense?.025f:.075f;
    }
}
void districtFinishes(Art& a,const std::filesystem::path& root) {
    struct Variant {
        Finish finish, base;
        const char* name;
        float scale=0;
    };
    constexpr std::array variants{
        Variant{PromenadeFlags,Paving,"quay-flags",.56f},
        Variant{ParkGravel,Paving,"crushed-shell-path",.68f}, Variant{RibbedTactile,TactilePaving,"tactile-ribs",1.4f},
        Variant{MeadowSoil,Ground,"sandy-loam",.24f}, Variant{OrchardSoil,Ground,"orchard-soil",.21f},
        Variant{ShoreSoil,Ground,"riparian-silt",.23f}, Variant{BankGrass,Lawn,"bank-grass",.65f},
        Variant{OrchardLawn,Lawn,"orchard-grass",.69f}, Variant{GravelShoulder,Shoulder,"gravel-edge",.62f},
        Variant{PlaneBark,Bark,"plane-bark",.62f}, Variant{BirchBark,Bark,"silver-birch",.87f},
        Variant{OrchardBark,Bark,"fruit-bark",.92f}, Variant{HedgeLeaves,FoliageDark,"hedge-leaves",1.39f},
        Variant{RedBrick,Brick,"red-brick",.55f}, Variant{CreamBrick,Brick,"cream-brick",.58f},
        Variant{BlueBrick,Brick,"glazed-brick",.64f}, Variant{SootBrick,Brick,"soot-brick",.54f},
        Variant{RusticatedStone,FoundryStone,"rusticated-stone",.31f},
        Variant{RibbedConcrete,Cement,"ribbed-precast",.60f}, Variant{BoardConcrete,Cement,"board-concrete",.46f},
        Variant{LimeRender,Stucco,"lime-render",.58f}, Variant{PaintedCladding,Siding,"painted-clapboard",.41f},
        Variant{BattenCladding,Siding,"board-and-batten",.53f},
        Variant{PressedSteel,CorrugatedMetal,"pressed-steel",.44f}, Variant{OxidizedZinc,CorrugatedMetal,"oxidized-zinc",.35f},
        Variant{CopperPanel,CorrugatedMetal,"copper-panel",.51f}, Variant{TerracottaRoof,RoofTile,"terracotta-roof",.39f},
        Variant{StandingSeamRoof,RoofTile,"standing-seam-roof",.49f}, Variant{GravelRoof,Roof,"gravel-roof",.39f},
        Variant{MarineSteel,BridgeSteel,"marine-steel",.83f}, Variant{Galvanized,WeatheredMetal,"pitted-galvanized",.76f},
        Variant{Boardwalk,Timber,"boardwalk",.44f}, Variant{SatinGlass,ArchitecturalGlass,"satin-glass",.55f},
        Variant{SpandrelGlass,CurtainGlass,"spandrel-glass",.58f},
        Variant{InteriorPlaster,InteriorPlaster,"painted-room",1.23f},
        Variant{InteriorTile,InteriorPlaster,"kitchen-tile",1.48f}, Variant{InteriorOak,InteriorPlaster,"parquet",1.18f},
        Variant{InteriorLinen,InteriorPlaster,"curtain-linen",2.7f}, Variant{InteriorBlind,InteriorPlaster,"woven-blinds",2.2f},
        Variant{InteriorWallpaper,InteriorPlaster,"wallpaper",.97f},
        Variant{InteriorAcoustic,InteriorCool,"acoustic-panels",1.15f}, Variant{InteriorStock,InteriorWarm,"stock-room",.94f},
        Variant{RetailPrint,InteriorPlaster,"retail-packaging",9.1f}, Variant{OfficeFiles,InteriorPlaster,"filing-board",6.2f},
        Variant{MeadowGrass,Foliage,"grass-blades",1.71f}, Variant{Stone,FoundryStone,"quay-stone",.37f},
        Variant{Cliff,FoundryStone,"stratified-rock",.25f}, Variant{Rubber,Rubber,"weathered-rubber",1.3f},
        Variant{YardPavers,CityWalk,"yard-clay-pavers",.64f}, Variant{YardCedar,Timber,"yard-weathered-cedar",.63f},
        Variant{YardMulch,Ground,"yard-mulch",1.08f}, Variant{BuildingPlinth,FoundryStone,"city-granite-plinth",.46f},
        Variant{SuburbanShingles,RoofTile,"asphalt-shingle-laps",.49f},
        Variant{ViaductConcrete,BoardConcrete,"viaduct-soffit",.22f},
        Variant{CoatedGirder,BridgeSteel,"coated-girder",.51f},
        Variant{TidalGranite,FoundryStone,"tidal-granite",.29f},
        Variant{StorefrontCeramic,BlueBrick,"storefront-ceramic",.57f},
        Variant{DrainGrating,CastIron,"drainage-grating",1.9f},
        Variant{HonedConcrete,BoardConcrete,"honed-concrete",.254f},
        Variant{PlazaTerrazzo,FoundryPaving,"plaza-terrazzo",.48f},
        Variant{ChampagneAlloy,AnodizedTrim,"champagne-alloy",.49f},
        Variant{SilkSpandrel,Glass,"silk-spandrel",.298f},
    };
    std::array<FinishTexture,variants.size()> surfaceTextures{};
    for (std::size_t i=0;i<variants.size();++i) {
        const auto& v=variants[i];
        const bool glass=v.finish==SatinGlass || v.finish==SpandrelGlass || v.finish==SilkSpandrel;
        surfaceTextures[i]={v.name,false,32,!glass};
    }
    const auto surfaces=preparedFinishes(a,root,surfaceTextures);
    for (std::size_t i=0;i<variants.size();++i) {
        const auto& v=variants[i];
        a.finish[v.finish]=a.finish[v.base];
        auto& finish=a.finish[v.finish];
        surfaces[i].surface.bind(finish);
        finish.surface=gfx::SurfaceKind::Textured;
        if (v.scale>0.f) finish.textureScale=v.scale;
        if (v.finish==SatinGlass || v.finish==SpandrelGlass || v.finish==SilkSpandrel || !finish.normalTexture.value ||
            finish.alphaMode!=gfx::AlphaMode::Opaque) continue;
        // Baked material maps define the main relief. Keep the extra grain
        // shallow enough to preserve grout, timber grain and metal profiling.
        if (finish.detail.cellsPerMetre>0.f) {
            const bool coated=finish.metallic>.45f || finish.clearcoat>.12f;
            finish.detail.color*=coated?.60f:.84f;
            finish.detail.relief*=coated?.65f:.92f;
            finish.detail.roughness*=coated?.90f:1.08f;
        } else {
            finish.detail={34.f,.073f,.062f,.136f};
        }
    }
    a.finish[PromenadeFlags].projection=gfx::TextureProjection::UV;
    a.finish[PromenadeFlags].textureScale=1.f;
    a.finish[PromenadeFlags].roughness=.92f;
    a.finish[ParkGravel].roughness=1.f;
    a.finish[ParkGravel].wetness=.13f;
    a.finish[BankGrass].albedo={.37f,.50f,.31f,1};
    a.finish[OrchardLawn].albedo={.49f,.55f,.34f,1};
    a.finish[OrchardSoil].macroVariation=.73f;
    a.finish[ShoreSoil].macroVariation=.40f;
    a.finish[BirchBark].albedo={.70f,.66f,.55f,1};
    a.finish[PlaneBark].albedo={.58f,.52f,.40f,1};
    auto& walk=a.finish[CityWalk];
    walk=a.finish[Paving];
    walk.albedo={.66f,.644f,.614f,1};
    walk.projection=gfx::TextureProjection::WeatheredUV;
    walk.macroVariation=0.f;
    walk.textureScale=1.f;
    stagePaving(a,PavingMix::Sidewalk).bind(walk);
    walk.normalScale=.62f;
    walk.detail={37.f,.055f,.071f,.098f};
    walk.roughness=.94f;
    walk.wetness=.47f;
    walk.wetnessVariation=.91f;
    walk.clearcoat=.054f;
    walk.clearcoatRoughness=.50f;

    auto& soffit=a.finish[ViaductConcrete];
    soffit.projection=gfx::TextureProjection::Triplanar;
    soffit.albedo={.89f,.89f,.86f,1};
    soffit.normalScale=.78f;
    soffit.occlusionStrength=.74f;
    soffit.macroVariation=.31f;
    auto& girder=a.finish[CoatedGirder];
    girder.projection=gfx::TextureProjection::UV;
    girder.albedo={.86f,.91f,.93f,1};
    girder.metallic=.63f;
    girder.roughness=.81f;
    girder.clearcoat=.14f;
    girder.clearcoatRoughness=.36f;
    girder.normalScale=.49f;
    girder.wetness=.28f;
    auto& tide=a.finish[TidalGranite];
    tide.projection=gfx::TextureProjection::UV;
    tide.albedo={.84f,.87f,.88f,1};
    tide.normalScale=.81f;
    tide.occlusionStrength=.88f;
    tide.wetness=.47f;
    tide.clearcoatRoughness=.48f;
    tide.wetnessVariation=.81f;
    auto& ceramic=a.finish[StorefrontCeramic];
    ceramic.projection=gfx::TextureProjection::Triplanar;
    ceramic.albedo={.91f,.91f,.90f,1};
    ceramic.roughness=.92f;
    ceramic.clearcoat=.34f;
    ceramic.clearcoatRoughness=.32f;
    ceramic.normalScale=.67f;
    auto& grating=a.finish[DrainGrating];
    grating.projection=gfx::TextureProjection::UV;
    grating.roughness=.91f;
    grating.clearcoatRoughness=.38f;
    grating.normalScale=.72f;
    a.material(TreeSprays,{.94f,.99f,.94f,1},.82f);
    auto& leaves=a.finish[TreeSprays];
    leaves.alphaMode=gfx::AlphaMode::Mask;
    leaves.alphaCutoff=.35f;
    CanopyRelief relief;
    auto image=canopyAtlas(a.textureSourceLimit>=1024?&relief:nullptr);
    leaves.albedoTexture=a.uploadToRenderer([&](auto& renderer) {
        return stageSurfaceMap(renderer,std::move(image),SurfaceMapChannel::Cutout,128,leaves.alphaCutoff);
    });
    a.art.preparedTextures.push_back(leaves.albedoTexture);
    if (!relief.normals.rgba.empty()) {
        const int edge=relief.normals.width;
        auto mips=prepareSurfaceRelief(std::move(relief.normals),std::move(relief.orm));
        leaves.normalTexture=a.uploadToRenderer([&](auto& renderer) {
            return renderer.stageTextureMips(edge,edge,std::move(mips.normal),false,gfx::TextureBlocks::BC5Normal,128);
        });
        a.art.preparedTextures.push_back(leaves.normalTexture);
        leaves.ormTexture=a.uploadToRenderer([&](auto& renderer) {
            return renderer.stageTextureMips(edge,edge,std::move(mips.orm),false,false,128);
        });
        a.art.preparedTextures.push_back(leaves.ormTexture);
        leaves.normalScale=.67f;
        leaves.roughness=.93f;
    }
    leaves.doubleSided=true;
    leaves.diffuseWrap=.23f;
    leaves.subsurface=.13f;
    leaves.subsurfaceRadius=.016f;
    leaves.subsurfaceColor={.37f,.59f,.18f,1};
    leaves.thinTransmission=.125f;
    leaves.sheen=.024f;
    leaves.windStrength=.049f;
    leaves.windWeightFromAlpha=true;
    leaves.temporalReactive=true;
    a.finish[FineCanopy]=leaves;
    a.finish[FineCanopy].castLocalShadow=false;
    a.finish[FineBark]=a.finish[Bark];
    for (const auto slot:{PlaneBark,BirchBark,OrchardBark,FineBark}) {
        auto& branches=a.finish[slot];
        branches.windStrength=leaves.windStrength;
        branches.windWeightFromAlpha=true;
        branches.castLocalShadow=false;
    }
    for (const auto slot:{FineGrass,FlowerPetals}) {
        a.material(slot,{.86f,.91f,.80f,1},.87f,false);
        auto& plant=a.finish[slot];
        plant.doubleSided=true;
        const bool petals=slot==FlowerPetals;
        plant.diffuseWrap=petals?.23f:.20f;
        plant.subsurface=petals?.23f:.13f;
        plant.subsurfaceRadius=petals?.016f:.008f;
        plant.subsurfaceColor=petals?Color{.97f,.88f,.76f,1}:Color{.55f,.72f,.28f,1};
        plant.thinTransmission=petals?.13f:.085f;
        plant.sheen=.087f;
        plant.windStrength=.037f;
        plant.temporalReactive=true;
    }
    a.finish[BlueBrick].clearcoat=.20f;
    a.finish[BlueBrick].roughness=1.f;
    a.finish[BlueBrick].clearcoatRoughness=.39f;
    a.finish[BattenCladding].metallic=0.f;
    a.finish[PressedSteel].metallic=.73f;
    a.finish[OxidizedZinc].metallic=.48f;
    a.finish[OxidizedZinc].roughness=.92f;
    a.finish[CopperPanel].metallic=.68f;
    a.finish[CopperPanel].roughness=.78f;
    a.finish[TerracottaRoof].metallic=0.f;
    a.finish[StandingSeamRoof].metallic=.72f;
    a.finish[StandingSeamRoof].roughness=.76f;
    a.finish[YardPavers].projection=gfx::TextureProjection::Triplanar;
    a.finish[YardPavers].albedo={.94f,.94f,.92f,1.f};
    a.finish[YardCedar].projection=gfx::TextureProjection::Triplanar;
    a.finish[YardCedar].doubleSided=true;
    a.finish[YardCedar].albedo={.90f,.87f,.82f,1.f};
    a.finish[YardMulch].projection=gfx::TextureProjection::Triplanar;
    a.finish[YardMulch].albedo={.78f,.72f,.66f,1.f};
    a.finish[BuildingPlinth].albedo={.85f,.86f,.86f,1.f};
    a.finish[BuildingPlinth].projection=gfx::TextureProjection::Triplanar;
    a.finish[SuburbanShingles].albedo={.83f,.84f,.86f,1.f};
    a.finish[SuburbanShingles].projection=gfx::TextureProjection::Triplanar;
    a.finish[Boardwalk].castShadow=false;
    a.finish[Boardwalk].wetness=.33f;
    a.finish[SatinGlass].roughness=.27f;
    a.finish[SatinGlass].albedo.a=.41f;
    a.finish[SpandrelGlass].albedo.a=.56f;
    a.finish[SpandrelGlass].glassReflectance=.198f;
    a.finish[SatinGlass].clearcoatRoughness=.22f;
    a.finish[SpandrelGlass].clearcoatRoughness=.145f;
    a.finish[InteriorBlind].projection=gfx::TextureProjection::Triplanar;
    a.finish[InteriorLinen].projection=gfx::TextureProjection::Triplanar;
    a.finish[InteriorTile].projection=gfx::TextureProjection::Triplanar;
    a.finish[InteriorOak].projection=gfx::TextureProjection::Triplanar;
    a.finish[InteriorWallpaper].projection=gfx::TextureProjection::Triplanar;
    a.finish[InteriorAcoustic].projection=gfx::TextureProjection::Triplanar;
    a.finish[InteriorStock].projection=gfx::TextureProjection::Triplanar;
    a.finish[InteriorPlaster].projection=gfx::TextureProjection::Triplanar;
    a.finish[MeadowGrass].castShadow=false;
    a.finish[MeadowGrass].doubleSided=true;
    a.finish[MeadowGrass].projection=gfx::TextureProjection::UV;
    // Prepare four tileable relief / colour / ORM sets once per city.
    // The high-frequency channels are mip filtered by the same surface
    // pipeline as scanned materials. No frame-time procedural texture work.
    const auto sheet=[&](float strength,const SurfaceSampler& sampler) {
        auto tile=shadeSurface(256,strength,sampler);
        return a.uploadToRenderer([&](auto& renderer){ return std::move(tile).upload(renderer); });
    };
    const auto alloy=sheet(.22f,[](float u,float v,uint32_t key) {
        const float brushed=tileNoise(u,v,8,183,907u)-.5f;
        const float pass=tileNoise(u,v,2,21,1831u)-.5f;
        const float t=.94f+.088f*brushed+.046f*pass+.026f*(random01(key+15u)-.5f);
        return SurfacePixel{{t*.984f,t,t*1.013f},brushed*.53f+pass*.25f,
            .80f-.17f*brushed+.09f*pass,1.f,.98f,.40f};
    });
    const auto powder=sheet(.47f,[](float u,float v,uint32_t key) {
        const float pit=tileNoise(u,v,83,83,1927u);
        const float stipple=random01(key+231u);
        const float t=.86f+.087f*pit+.04f*stipple;
        return SurfacePixel{{t,t,t},.38f*pit+.18f*stipple,.94f-.14f*pit,.92f+.08f*pit,.70f,.68f};
    });
    const auto enamel=sheet(.41f,[](float u,float v,uint32_t key) {
        const float run=tileNoise(u,v,52,4,383u);
        const float spray=tileNoise(u,v,9,13,71u);
        const float flake=rf::clamp((run*.47f+spray*.37f+random01(key+757u)*.16f-.713f)*7.f);
        const float t=.977f-.13f*run-.32f*flake;
        return SurfacePixel{{t,t-.13f*flake,t-.24f*flake},.11f*spray-.29f*flake,
            .34f+.17f*run+.24f*flake,.99f-.31f*flake,.15f+.51f*flake,.27f+.6f*flake};
    });
    const auto fabric=sheet(.31f,[](float u,float v,uint32_t key) {
        const float fibre=tileNoise(u,v,114,5,719u)+tileNoise(u,v,4,117,1297u)-1.f;
        const float seam=rf::clamp(1.f-std::abs(v-.5f)*112.f);
        const float t=.938f+.07f*fibre-.089f*seam;
        return SurfacePixel{{t,t,t},.35f*fibre+.48f*seam,.72f+.08f*random01(key),1.f-.12f*seam,0.f,.62f};
    });
    bindFinish(a,TowerBand,alloy,1.64f,.22f,{87.f,.028f,.016f,.054f});
    bindFinish(a,AnodizedTrim,alloy,.79f,.24f,{110.f,.032f,.012f,.056f});
    bindFinish(a,SignHousing,powder,.71f,.49f,{95.f,.06f,.025f,.076f});
    bindFinish(a,PortEnamel,enamel,3.26f,.73f,{28.f,.085f,.06f,.14f});
    bindFinish(a,CanopyFabric,fabric,1.94f,.41f,{66.f,.05f,.04f,.087f});
    a.finish[AnodizedTrim].anisotropy=.32f;
    a.finish[TowerBand].anisotropy=.26f;
    auto& paint=a.finish[PortEnamel];
    paint.macroVariation=.31f;
    paint.metallic=1.f;
    paint.clearcoat=.32f;
    paint.clearcoatRoughness=.24f;
    paint.wetness=.30f;
    paint.wetnessVariation=.63f;
    a.finish[CanopyFabric].diffuseWrap=.18f;
    a.finish[CanopyFabric].macroVariation=.09f;

    // Keep the baked joints and grain at their authored scale. World-space variation breaks
    // up repeated tiles over whole blocks while the existing detail layer filters with distance.
    struct FinishResponse {
        Finish finish;
        float variation,normal;
    };
    constexpr std::array responses{
        FinishResponse{RedBrick,.53f,.74f}, FinishResponse{CreamBrick,.42f,.66f},
        FinishResponse{BlueBrick,.25f,.53f}, FinishResponse{SootBrick,.63f,.66f},
        FinishResponse{RusticatedStone,.48f,.78f}, FinishResponse{RibbedConcrete,.44f,.67f},
        FinishResponse{BoardConcrete,.56f,.63f}, FinishResponse{LimeRender,.43f,.47f},
        FinishResponse{PaintedCladding,.32f,.54f}, FinishResponse{BattenCladding,.36f,.61f},
        FinishResponse{PressedSteel,.35f,.60f}, FinishResponse{OxidizedZinc,.52f,.54f},
        FinishResponse{CopperPanel,.55f,.50f}, FinishResponse{TerracottaRoof,.52f,.68f},
        FinishResponse{StandingSeamRoof,.35f,.56f}, FinishResponse{GravelRoof,.58f,.59f},
        FinishResponse{MarineSteel,.43f,.26f}, FinishResponse{Galvanized,.31f,.41f},
        FinishResponse{YardPavers,.35f,.48f}, FinishResponse{YardCedar,.29f,.42f},
        FinishResponse{YardMulch,.33f,.54f}, FinishResponse{BuildingPlinth,.40f,.60f},
        FinishResponse{SuburbanShingles,.36f,.51f},
        FinishResponse{InteriorPlaster,0.f,.31f}, FinishResponse{InteriorTile,0.f,.52f},
        FinishResponse{InteriorLinen,0.f,.44f}, FinishResponse{InteriorBlind,0.f,.42f},
    };
    for (const auto& response:responses) {
        auto& surface=a.finish[response.finish];
        surface.macroVariation=response.variation;
        surface.normalScale=response.normal;
    }
    for (const auto f:{InteriorWarm,InteriorCool}) {
        const auto& plaster=a.finish[InteriorPlaster];
        auto& m=a.finish[f];
        SurfaceMaps{plaster.albedoTexture,plaster.normalTexture,plaster.ormTexture,plaster.virtualTexture}.bind(m);
        m.projection=plaster.projection;
        m.textureScale=plaster.textureScale;
        m.normalScale=plaster.normalScale;
        m.detail=plaster.detail;
    }

    for (const auto slot:{HonedConcrete,ChampagneAlloy,SilkSpandrel,PlazaTerrazzo}) {
        auto& m=a.finish[slot];
        const bool panel=slot==ChampagneAlloy || slot==SilkSpandrel;
        m.albedo={1,1,1,1};
        m.roughness=1.f;
        m.metallic=1.f;
        m.projection=gfx::TextureProjection::Triplanar;
        m.castShadow=true;
        m.normalScale=panel?.38f:.64f;
        m.clearcoat=slot==SilkSpandrel?.56f:slot==ChampagneAlloy?.16f:0.f;
        m.clearcoatRoughness=.15f;
        m.macroVariation=panel?.025f:.15f;
        m.detail=panel?gfx::MaterialDetail{36.f,.013f,.009f,.018f}:gfx::MaterialDetail{41.f,.081f,.059f,.105f};
    }

    struct FacadeResponse {
        Color tint;
        float normal,environmentSpecular,occlusion,occupied,floorVariation,nightRadiance;
        gfx::MaterialDetail detail;
    };
    constexpr std::array facadeResponses{
        FacadeResponse{{.95f,.97f,.99f,1},.34f,1.f,.76f,.47f,.31f,2.68f,{49.f,.018f,.012f,.026f}},
        FacadeResponse{{.97f,.96f,.94f,1},.74f,.91f,.86f,.53f,.19f,2.04f,{37.f,.073f,.048f,.105f}},
        FacadeResponse{{.98f,.97f,.94f,1},.74f,.85f,.81f,.60f,.13f,1.67f,{43.f,.054f,.034f,.084f}},
        FacadeResponse{{.95f,.96f,.96f,1},.56f,.95f,.77f,.31f,.24f,2.14f,{52.f,.037f,.021f,.064f}},
        FacadeResponse{{1.f,1.f,1.f,1},.42f,1.f,.82f,.43f,.27f,1.95f,{37.f,.022f,.008f,.016f}},
    };
    static_assert(facadeResponses.size()==facadeMaterials.size());
    struct Atlas { Finish finish; const char* name; };
    constexpr std::array rooms{
        Atlas{LoungeRoom,"room-lounge"},Atlas{KitchenRoom,"room-kitchen"},Atlas{ReadingRoom,"room-reading"},
        Atlas{StudioRoom,"room-studio"},Atlas{WorkRoom,"room-workroom"},Atlas{StairRoom,"room-stairs"},
        Atlas{ConferenceRoom,"room-conference"},Atlas{ServerRoom,"room-server"},Atlas{CafeRoom,"room-cafe"},
        Atlas{ConservatoryRoom,"room-conservatory"},Atlas{MusicRoom,"room-music"},Atlas{LaundryRoom,"room-laundry"},
        Atlas{HearthRoom,"room-hearth"},Atlas{GalleyRoom,"room-galley"},Atlas{LibraryRoom,"room-library"},
        Atlas{DraftingRoom,"room-drafting"},Atlas{ToolRoom,"room-tool"},Atlas{LiftRoom,"room-lift"},
        Atlas{Boardroom,"room-boardroom"},Atlas{NetworkRoom,"room-network"},Atlas{BakeryRoom,"room-bakery"},
        Atlas{OrchidRoom,"room-orchid"},Atlas{StringsRoom,"room-strings"},Atlas{UtilityRoom,"room-utility"},
        Atlas{CinemaRoom,"room-cinema"},Atlas{PantryRoom,"room-pantry"},Atlas{StudyRoom,"room-study"},
        Atlas{Newsroom,"room-newsroom"},Atlas{MachineRoom,"room-machine"},Atlas{LandingRoom,"room-landing"},
        Atlas{LectureRoom,"room-lecture"},Atlas{ElectronicsRoom,"room-electronics"},Atlas{EspressoRoom,"room-espresso"},
        Atlas{NurseryRoom,"room-nursery"},Atlas{MixingRoom,"room-mixing"},Atlas{LaundromatRoom,"room-laundromat"},
    };
    static_assert(rooms.size()==authoredRooms);
    static_assert([](const auto& slots) {
        for (unsigned i=0;i<slots.size();++i)
            if (slots[i].finish!=roomBackdrop(i)) return false;
        return true;
    }(rooms));
    constexpr auto facadeCount=facadeMaterials.size()*facadeMaterials.front().size();
    std::array<FinishTexture,facadeCount+rooms.size()> atlasTextures{};
    std::size_t atlasIndex=0;
    for (unsigned group=0;group<facadeMaterials.size();++group) {
        const auto& response=facadeResponses[group];
        for (const auto& facade:facadeMaterials[group]) {
            const auto finish=facade.finish;
            const FacadeOccupancy occupancy{facadeColumns(finish),facadeRows(finish),response.occupied,
                response.floorVariation,281u+unsigned(finish)*31469u};
            atlasTextures[atlasIndex++]={facade.texture,true,64,true,occupancy};
        }
    }
    for (const auto& room:rooms) atlasTextures[atlasIndex++]={room.name,true,64,true,{},roomStyleIndex(room.finish)+1u};
    const auto atlases=preparedFinishes(a,root,atlasTextures);
    a.art.facadeAtlases.reserve(2u*facadeCount);
    atlasIndex=0;
    for (unsigned group=0;group<facadeMaterials.size();++group) {
        const auto& response=facadeResponses[group];
        for (const auto& facade:facadeMaterials[group]) {
            const auto finish=facade.finish;
            const auto& maps=atlases[atlasIndex++];
            a.material(finish,response.tint,1.f);
            auto& m=a.finish[finish];
            maps.surface.bind(m);
            m.emissiveTexture=maps.emission;
            if (m.albedoTexture.value && m.normalTexture.value && m.ormTexture.value && m.emissiveTexture.value)
                a.art.facadeAtlases.push_back(m.albedoTexture);
            const auto profile=districtProfile(finish);
            if (group==unsigned(FacadeGroup::District)) {
                // Coverage lives in the same mip as the pane roughness, never in the frame colour.
                constexpr std::array paneReflection{.32f,.29f,.265f,.30f};
                m.glassReflectance=profile<=FacadeAurum?paneReflection[profile-FacadeGlacier]:
                    profile<=FacadeModular?.19f:.149f;
                m.filterDistantEmission=true;
                m.wetnessVariation=0.f;
            } else if (quayFacade(finish)) {
                constexpr std::array reflectance{.245f,.134f,.153f,.119f};
                m.glassReflectance=reflectance[group];
                m.filterDistantEmission=true;
                m.wetnessVariation=0.f;
            }
            // Project the same soft relief on the older facade families too.
            // Their alpha is drainage, so only use pane coverage where authored.
            m.filterDistantEmission=true;
            m.normalScale=response.normal;
            m.detail=response.detail;
            m.indirectSpecular=response.environmentSpecular*(profile>=FacadeGlacier && profile<=FacadeModular?.83f:1.f);
            m.occlusionStrength=response.occlusion;
            m.emissive={response.nightRadiance,response.nightRadiance,response.nightRadiance,1};
            // The packed map separates dielectric panes and masonry from exposed metal.
            m.metallic=1.f;
            auto& second=a.finish[secondFacades[finish]];
            second=m;
            second.albedoTexture=maps.alternateColor;
            second.emissiveTexture=maps.alternateLight;
            if (second.albedoTexture.value && second.emissiveTexture.value)
                a.art.facadeAtlases.push_back(second.albedoTexture);
        }
    }
    for (const auto& room:rooms) {
        const auto& maps=atlases[atlasIndex++];
        a.material(room.finish,{.74f,.73f,.70f,1},.91f,false);
        auto& m=a.finish[room.finish];
        maps.surface.bind(m);
        m.emissiveTexture=maps.emission;
        const auto family=roomFamily(room.finish);
        const bool cool=family==StudioRoom || family==ServerRoom || family==ConferenceRoom || family==WorkRoom;
        const bool amber=family==LoungeRoom || family==CafeRoom || family==ReadingRoom;
        m.emissive=cool?Color{1.31f,1.84f,2.29f,1}:amber?Color{2.32f,1.52f,.87f,1}:Color{1.88f,1.70f,1.39f,1};
        m.normalScale=.20f;
        m.occlusionStrength=.72f;
        m.interiorDepthMetres=.80f;
        auto& dark=a.finish[darkRoomFinish(room.finish)];
        dark=m;
        dark.emissive={0,0,0,1};
        dark.emissiveTexture={};
        const auto style=roomBackdrop(authoredRooms+roomStyleIndex(room.finish));
        auto& second=a.finish[style];
        second=m;
        second.albedoTexture=maps.alternateColor;
        second.emissiveTexture=maps.alternateLight;
        auto& unlit=a.finish[darkRoomFinish(style)];
        unlit=dark;
        unlit.albedoTexture=maps.alternateColor;
    }
}

} // namespace relay::scenery
